#include "NativeExtensionLoader.h"

#include <QLibrary>
#include <QList>
#include <QSet>
#include <QSharedPointer>
#include <QString>

#include <cstring>

namespace nextpilot::plotscope::workbench {
namespace {

// 库常驻注册表：QLibrary 实例永不析构（析构才触发 unload，不析构即事实禁 dlclose）。
// 有意泄漏的单例惯用法：函数内 static 会在进程退出时经 __cxa_atexit 析构并触发
// dlclose（IKZ621 A2 评审阻断项），因此必须绕过退出析构——new 出去永不 delete。
// 进程生命周期内存活是冻结契约（A2），不是泄漏。
QList<QSharedPointer<QLibrary>> &residentLibraries()
{
    static QList<QSharedPointer<QLibrary>> &libs = *new QList<QSharedPointer<QLibrary>>;
    return libs;
}

// ---- 外部 vtable 数据的安全读取边界（IKZ621 评审：坏库不得挂死工作台）----
// next 链与 roles 数组完全来自外部 .so，可能成环/缺 NULL 结尾：
//   - 链遍历上限 kMaxChainNodes，配合已访问集合判环；
//   - roles 数组上限 kMaxRoles；C 字符串读取一律带长度上限（strnlen/strncmp）。
// 彻底防住恶意指针只能靠独立进程，但"坏数据 fail-closed"边界先在进程内做到。
constexpr int kMaxChainNodes = 64;
constexpr int kMaxRoles = 32;
constexpr int kMaxAbiChars = 64;
constexpr int kMaxIdChars = 128;

// abi 逐字比对（带长度上限：缺 NUL 结尾的字符串不会越界读出界外）。
bool abiEquals(const char *abi) { return abi && std::strncmp(abi, PS_NATIVE_ABI_NAME, kMaxAbiChars) == 0; }

// 有界长度（strnlen 是 POSIX 而非 C++ 标准，自带实现）。
int boundedLen(const char *s, int max)
{
    for (int i = 0; i < max; ++i)
        if (s[i] == '\0')
            return i;
    return max;
}

QString boundedId(const char *id)
{
    if (!id)
        return QString();
    return QString::fromUtf8(id, boundedLen(id, kMaxIdChars));
}

// 有界 C 字符串与 QString 比较：不调用 strlen，缺 NUL 结尾也只读到 max 为止。
bool boundedEquals(const char *s, const QString &target)
{
    return s && QString::fromUtf8(s, boundedLen(s, kMaxIdChars)) == target;
}

// vtable 结点的 roles 数组（NULL 结尾）是否包含 role；带条数上限。
// 注意：不能用 QLatin1String(node->roles[i])，其构造隐含 strlen 会无界读。
bool nodeHasRole(const ps_native_vtable_v1 *node, const QString &role)
{
    if (!node->roles)
        return false;
    for (int i = 0; i < kMaxRoles && node->roles[i]; ++i)
        if (boundedEquals(node->roles[i], role))
            return true;
    return false;
}

// 收集并校验整条 vtable 链（安全遍历的唯一入口，评审阻断项修复）：
//   1. 步数上限 + 已访问集合，环/超长链直接 fail-closed；
//   2. 每个结点先读 struct_size（唯一允许在最前读的字段），确认下限后才读
//      abi/provider_id/roles/next，避免"只有 struct_size 的截断 vtable"越界读。
bool collectChain(const ps_native_vtable_v1 *head, QList<const ps_native_vtable_v1 *> &nodes, QString &error)
{
    QSet<const void *> visited;
    for (const ps_native_vtable_v1 *node = head; node; node = node->next)
    {
        if (visited.contains(node))
        {
            error = QStringLiteral("vtable 链成环（外部数据非法）");
            return false;
        }
        visited.insert(node);
        if (nodes.size() >= kMaxChainNodes)
        {
            error = QStringLiteral("vtable 链过长（>%1 结点，疑似成环）").arg(kMaxChainNodes);
            return false;
        }
        // 先验 struct_size，再读其余字段——顺序不可颠倒（截断 vtable 防越界）。
        if (node->struct_size < sizeof(ps_native_vtable_v1))
        {
            error = QStringLiteral("struct_size 过小: %1 < %2").arg(node->struct_size).arg(sizeof(ps_native_vtable_v1));
            return false;
        }
        if (!abiEquals(node->abi))
        {
            error = QStringLiteral("abi 不匹配（期望 %1）").arg(QLatin1String(PS_NATIVE_ABI_NAME));
            return false;
        }
        nodes.append(node);
    }
    return true;
}

} // namespace

NativeLoadResult loadNativeProvider(const QString &libraryPath, const QList<NativeProviderDecl> &expectedProviders)
{
    NativeLoadResult result;
    if (libraryPath.isEmpty() || expectedProviders.isEmpty())
    {
        result.error = QStringLiteral("加载参数为空");
        return result;
    }

    auto lib = QSharedPointer<QLibrary>::create(libraryPath);
    if (!lib->load())
    {
        result.error = QStringLiteral("库加载失败: %1").arg(lib->errorString());
        return result;
    }
    residentLibraries().append(lib); // 常驻：无论成败，已加载的库永不卸载

    auto factory = reinterpret_cast<ps_native_create_fn>(lib->resolve(kNativeCreateSymbol));
    if (!factory)
    {
        result.error =
            QStringLiteral("缺少工厂符号 %1: %2").arg(QLatin1String(kNativeCreateSymbol), lib->errorString());
        return result;
    }

    const ps_native_vtable_v1 *head = factory();
    if (!head)
    {
        result.error = QStringLiteral("工厂返回空");
        return result;
    }

    // 链收集 + 每结点 struct_size/abi 校验（带环检测，一次遍历完成原校验 1/2）。
    QList<const ps_native_vtable_v1 *> nodes;
    if (!collectChain(head, nodes, result.error))
        return result;

    // manifest providers[] 与链上 (id, role) 匹配，多缺都 fail-closed。
    QList<const ps_native_vtable_v1 *> matched;
    for (const NativeProviderDecl &decl : expectedProviders)
    {
        const ps_native_vtable_v1 *hit = nullptr;
        for (const ps_native_vtable_v1 *node : nodes)
        {
            if (node->provider_id && boundedId(node->provider_id) == decl.id && nodeHasRole(node, decl.role))
            {
                hit = node;
                break;
            }
        }
        if (!hit)
        {
            result.error = QStringLiteral("vtable 链上找不到 provider(id=%1, role=%2)").arg(decl.id, decl.role);
            return result;
        }
        matched.append(hit);
    }
    for (const ps_native_vtable_v1 *node : nodes)
    {
        bool declared = false;
        const QString nodeId = boundedId(node->provider_id);
        for (const NativeProviderDecl &decl : expectedProviders)
            if (!nodeId.isEmpty() && nodeId == decl.id)
                declared = true;
        if (!declared)
        {
            result.error = QStringLiteral("vtable 有 manifest 未声明的 provider: %1").arg(nodeId);
            return result;
        }
    }

    // probe 自检（v1 唯一槽位，必须存在且返回 0）。
    for (int i = 0; i < expectedProviders.size(); ++i)
    {
        const ps_native_vtable_v1 *node = matched[i];
        if (!node->probe)
        {
            result.error = QStringLiteral("provider %1 缺 probe 槽位").arg(boundedId(node->provider_id));
            return result;
        }
        const int32_t code = node->probe(node->instance);
        if (code != 0)
        {
            result.error = QStringLiteral("provider %1 probe 自检失败: %2").arg(boundedId(node->provider_id)).arg(code);
            return result;
        }
        result.providers.append(NativeProvider{node, expectedProviders[i].id});
    }
    return result;
}

void NativeProviderContribution::initialize(nextpilot::plotscope::instantiation::InstantiationService &)
{
    // 数据调用归数据面（另卡接入）；本贡献只负责把 provider 生命周期挂在激活面上。
}

void NativeProviderContribution::dispose()
{
    // 库常驻契约（A2）：不释放 provider 实例、不卸载库。v1 无卸载槽，
    // provider 实例存活至进程结束与 residentLibraries() 同生命周期。
}

} // namespace nextpilot::plotscope::workbench
