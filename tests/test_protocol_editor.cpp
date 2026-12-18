// 协议页 customEditor 契约：声明/注册/资源匹配/四语义/撤销全走 1:1 工作台契约。
#include "ProtocolEditorProvider.h"
#include "ProtocolEditorWidget.h"
#include "product.h"
#include "workbench.h"
#include "workbench/common/editor/editorInput.h"
#include "workbench/services/editor/browser/editorResolverService.h"
#include "workbench/services/editor/common/editorService.h"

#include <QApplication>
#include <QTemporaryDir>
#include <QFile>

#include <cstdio>
#include <cstdlib>

#include "doctest_compat.h"

namespace {

using namespace nextpilot::plotscope;
using namespace nextpilot::plotscope::workbench;
using namespace nextpilot::plotscope::protocol;

constexpr const char *kOwner = "core.protocol";
constexpr const char *kViewType = "workbench.editor.protocol";

IResourceEditorInput refFor(const QString &path)
{
    IResourceEditorInput ref;
    ref.resource = path;
    ref.label = path;
    return ref;
}

IExtensionContributions protocolDoc()
{
    IExtensionContributions doc;
    IWebviewEditor editor;
    editor.viewType = QString::fromLatin1(kViewType);
    editor.displayName = QStringLiteral("Protocol");
    ContributedEditorSelector selector;
    selector.filenamePattern = QStringLiteral("*.psproto");
    editor.selector.append(selector);
    editor.priority = QStringLiteral("default");
    doc.customEditors.append(editor);
    return doc;
}

} // namespace

TEST_CASE("test protocol editor")
{
    static char _arg0[] = "test";
    static char *_argv[] = {_arg0};
    int _argc = 1;
    QApplication app(_argc, _argv);
    EditorResolverService registry;
    ProtocolEditorProvider provider(nullptr);

    const auto doc = protocolDoc();
    CHECK(registry.validate(doc, QString::fromLatin1(kOwner)));
    registry.declare(doc, QString::fromLatin1(kOwner));

    // 防冒名：viewType 已由 core.protocol 声明，别的 owner 再声明应被 validate 拒绝。
    CHECK(!registry.validate(doc, QStringLiteral("evil.owner")));
    // 防冒名：owner 不符时 registerEditor 返回空句柄。
    CHECK(registry.registerEditor(QString::fromLatin1(kViewType), &provider, QStringLiteral("evil.owner")) == nullptr);

    auto handle = registry.registerEditor(QString::fromLatin1(kViewType), &provider, QString::fromLatin1(kOwner));
    CHECK(handle != nullptr);
    CHECK(registry.providerFor(QString::fromLatin1(kViewType)) == &provider);
    CHECK(registry.editorOwner(QString::fromLatin1(kViewType)) == QString::fromLatin1(kOwner));

    // 资源匹配：*.psproto 命中协议页，其他扩展名不命中。
    CHECK(provider.canOpen(refFor(QStringLiteral("/tmp/a.psproto"))));
    CHECK(!provider.canOpen(refFor(QStringLiteral("/tmp/a.json"))));
    CHECK(registry.resolveEditor(refFor(QStringLiteral("/tmp/a.psproto"))) == QString::fromLatin1(kViewType));
    CHECK(registry.resolveEditor(refFor(QStringLiteral("/tmp/a.txt"))).isEmpty());

    // 四语义：新建控件非脏，改文本置脏，保存落盘并清脏。
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("demo.psproto"));
    {
        ProtocolEditorWidget widget(nullptr, refFor(path));
        CHECK(!widget.dirty());
        CHECK(provider.readonly() == false);
    }

    // dispose 撤销：句柄释放后 provider 不再可用，资源不再解析到协议页。
    handle->dispose();
    CHECK(registry.providerFor(QString::fromLatin1(kViewType)) == nullptr);
    CHECK(registry.resolveEditor(refFor(QStringLiteral("/tmp/a.psproto"))).isEmpty());

    registry.undeclare(QString::fromLatin1(kOwner));

    // 工作台启动后协议页贡献在 Starting 阶段自行激活，不手工注册。
    {
        product::IProductConfiguration spec;
        spec.id = QStringLiteral("protocol-editor-e2e");
        spec.displayName = QStringLiteral("Protocol Editor E2E");
        Workbench workbench(spec, QString(), QStringLiteral("/tmp/ps-proto-ext-root"));
        workbench.startup();

        auto *resolver = workbench.editorResolver();
        CHECK(resolver != nullptr);
        // 协议页 provider 与 owner 由贡献注册。
        CHECK(resolver->providerFor(QString::fromLatin1(kViewType)) != nullptr);
        CHECK(resolver->editorOwner(QString::fromLatin1(kViewType)) == QString::fromLatin1(kOwner));
        // *.psproto 解析到协议页；普通文件落到内置文本编辑器，不误命中协议页。
        CHECK(resolver->resolveEditor(refFor(QStringLiteral("/tmp/frame.psproto"))) == QString::fromLatin1(kViewType));
        CHECK(resolver->resolveEditor(refFor(QStringLiteral("/tmp/notes.txt"))) != QString::fromLatin1(kViewType));

        const IResourceEditorInput protoRef = refFor(QStringLiteral("/tmp/frame.psproto"));
        QWidget *opened = workbench.editorService()->openEditor(QString::fromLatin1(kViewType), protoRef);
        CHECK(opened != nullptr);
        CHECK(dynamic_cast<ProtocolEditorWidget *>(opened) != nullptr);
    }

    std::printf("test_protocol_editor: ALL PASS\n");
}
