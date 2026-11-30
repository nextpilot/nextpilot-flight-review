#include "PlotCommands.h"

#include "AppContext.h"
#include "ICommands.h"
#include "IIntentExecutor.h"
#include "IStatusbarService.h"
#include "InstantiationService.h"

#include <QApplication>
#include <QCursor>
#include <QMenu>
#include <QFileDialog>
#include <QJsonDocument>
#include <QJsonObject>
#include <QWidget>

namespace nextpilot::plotscope::plot {
namespace {

using foundation::fail;
using foundation::Result;

// 动作 data → 视图动作参数：对象直接摊平，非 JSON 字符串按 "application" 传入
// （与工作台里 view action 的入参口径一致，按钮/图库/脚本同一语义）。
QVariantMap paramsOf(const QVariantMap &args)
{
    QVariantMap params;
    const QString data = args.value(QStringLiteral("data")).toString();
    if (data.isEmpty())
        return params;
    QJsonParseError perr;
    const QJsonDocument doc = QJsonDocument::fromJson(data.toUtf8(), &perr);
    if (perr.error == QJsonParseError::NoError && doc.isObject())
    {
        const QJsonObject obj = doc.object();
        for (auto it = obj.begin(); it != obj.end(); ++it)
            params.insert(it.key(), it.value().toVariant());
    }
    else
        params.insert(QStringLiteral("application"), data);
    return params;
}

struct PlotActions
{
    context::AppContext *ctx = nullptr;
    intent::IIntentExecutor *exec = nullptr;
    instantiation::InstantiationService *services = nullptr;
    workbench::ICommands *commands = nullptr;

    void message(const QString &text) const
    {
        if (!services)
            return;
        if (auto *status = services->getService<workbench::IStatusbarService>(QStringLiteral("vscode.statusbar")))
            status->flash(text);
    }

    bool view(const QString &op, const QVariantMap &params, Result<QVariant> *out = nullptr) const
    {
        QVariant value;
        Result<QVariant> result(value);
        const bool routed = ctx->interactions().dispatchViewAction(op, params, result);
        if (out)
            *out = result;
        return routed;
    }

    bool intent(const QString &op, const QVariantMap &params) const
    {
        intent::Intent request;
        request.op = op;
        request.params = params;
        const Result<intent::IntentResult> r = exec->execute(request);
        return bool(r);
    }
};

} // namespace

bool installPlotCommands(instantiation::InstantiationService *services, context::AppContext *appCtx,
                         intent::IIntentExecutor *executor)
{
    if (!services || !appCtx || !executor)
        return false;
    auto *commands = services->getService<workbench::ICommands>(QStringLiteral("vscode.commands"));
    if (!commands)
        return false;

    PlotActions act;
    act.ctx = appCtx;
    act.exec = executor;
    act.services = services;
    act.commands = commands;

    static bool installed = false;
    if (installed)
        return true;

    // 图表类型库：plot.type.<kind> → 切图型；切不成再落到专用仪表视图。
    static const char *kKinds[] = {"timeseries", "xy",  "scatter",   "traj3d",  "map",     "bar",
                                   "histogram",  "fft", "surface3d", "horizon", "compass", "gauge"};
    for (const char *raw : kKinds)
    {
        const QString kind = QString::fromLatin1(raw);
        commands->registerCommand(
            QStringLiteral("plot.type.") + kind, [act, kind](const QVariantMap &) -> Result<QVariant> {
                QVariantMap p;
                p.insert(QStringLiteral("type"), kind);
                QVariant rv;
                Result<QVariant> r(rv);
                const bool handled = act.view(QStringLiteral("plot.setType"), p, &r) && r &&
                                     r.value().toMap().value(QStringLiteral("handled")).toBool();
                if (!handled)
                {
                    QVariantMap ip;
                    ip.insert(QStringLiteral("kind"), kind);
                    QVariant irv;
                    Result<QVariant> ir(irv);
                    if (!(act.view(QStringLiteral("plot.instrument.open"), ip, &ir) && ir && ir.value().toBool()))
                        act.message(QStringLiteral("图型「%1」待接入").arg(kind));
                }
                act.message(QStringLiteral("图型: %1").arg(kind));
                return Result<QVariant>(QVariant(true));
            });
    }

    // 布局大按钮：data="pick" 弹 m×n 选择器，否则用固定网格。
    commands->registerCommand(QStringLiteral("figure.grid"), [act](const QVariantMap &args) -> Result<QVariant> {
        const QString op = args.value(QStringLiteral("data")) == QStringLiteral("pick")
                               ? QStringLiteral("figure.grid.pick")
                               : QStringLiteral("figure.grid");
        return act.view(op, paramsOf(args))
                   ? Result<QVariant>(QVariant(true))
                   : Result<QVariant>(fail(QStringLiteral("E_VIEW_ACTION"), QStringLiteral("网格动作未注册")));
    });

    // 网格线：X / Y 各有开关，归一到 plot.grid {axis}。
    for (const char *axis : {"x", "y"})
    {
        const QString axisName = QString::fromLatin1(axis);
        commands->registerCommand(
            QStringLiteral("plot.grid.") + axisName, [act, axisName](const QVariantMap &args) -> Result<QVariant> {
                QVariantMap p = paramsOf(args);
                p.insert(QStringLiteral("axis"), axisName);
                return act.view(QStringLiteral("plot.grid"), p)
                           ? Result<QVariant>(QVariant(true))
                           : Result<QVariant>(fail(QStringLiteral("E_VIEW_ACTION"), QStringLiteral("网格动作未注册")));
            });
    }

    // 导出：选路径是 GUI 交互，归呈现层；落盘仍走 plot.export.* 视图动作。
    for (const char *fmt : {"png", "csv"})
    {
        const QString format = QString::fromLatin1(fmt);
        commands->registerCommand(
            QStringLiteral("plot.export.") + format, [act, format](const QVariantMap &args) -> Result<QVariant> {
                const bool png = format == QStringLiteral("png");
                const QString path = QFileDialog::getSaveFileName(
                    QApplication::activeWindow(), png ? QStringLiteral("导出 PNG") : QStringLiteral("导出 CSV"),
                    QString(), png ? QStringLiteral("PNG 图片 (*.png)") : QStringLiteral("CSV 表格 (*.csv)"));
                if (path.isEmpty())
                    return Result<QVariant>(QVariant(false)); // 用户取消
                QVariantMap p = paramsOf(args);
                p.insert(QStringLiteral("path"), path);
                return act.view(QStringLiteral("plot.export.") + format, p)
                           ? Result<QVariant>(QVariant(true))
                           : Result<QVariant>(fail(QStringLiteral("E_VIEW_ACTION"), QStringLiteral("导出动作未注册")));
            });
    }

    // 截图：抓当前窗口存 PNG（GUI 能力，归呈现层）。
    commands->registerCommand(QStringLiteral("plot.screenshot"), [act](const QVariantMap &) -> Result<QVariant> {
        QWidget *window = QApplication::activeWindow();
        if (!window)
            return Result<QVariant>(fail(QStringLiteral("E_NO_WINDOW"), QStringLiteral("没有活动窗口")));
        const QString path = QFileDialog::getSaveFileName(
            window, QStringLiteral("截图"), QStringLiteral("plotscope.png"), QStringLiteral("PNG 图片 (*.png)"));
        if (path.isEmpty())
            return Result<QVariant>(QVariant(false));
        if (!window->grab().save(path))
            return Result<QVariant>(fail(QStringLiteral("E_IO"), QStringLiteral("截图写入失败")));
        return Result<QVariant>(QVariant(true));
    });

    // 「网格」下拉：菜单内容归 plot（工作台只提供按钮位，不再持有 QMenu）。
    commands->registerCommand(QStringLiteral("plot.grid.menu"), [act](const QVariantMap &) -> Result<QVariant> {
        QVariantMap state;
        QVariant qv;
        Result<QVariant> q(qv);
        if (act.view(QStringLiteral("plot.grid.query"), QVariantMap(), &q) && q)
            state = q.value().toMap();
        QMenu menu;
        auto toggle = [act, &menu, &state](const QString &label, const QString &axis) {
            QAction *a = menu.addAction(label);
            a->setCheckable(true);
            a->setChecked(state.value(axis).toBool());
            QObject::connect(a, &QAction::triggered, &menu, [act, axis, on = state.value(axis).toBool()] {
                QVariantMap p;
                p.insert(QStringLiteral("axis"), axis);
                p.insert(QStringLiteral("on"), !on);
                QVariant rv;
                Result<QVariant> r(rv);
                if (!act.view(QStringLiteral("plot.grid"), p, &r))
                    act.message(QStringLiteral("网格线切换失败"));
            });
        };
        toggle(QStringLiteral("X 网格线"), QStringLiteral("x"));
        toggle(QStringLiteral("Y 网格线"), QStringLiteral("y"));
        menu.addSeparator();
        QAction *off = menu.addAction(QStringLiteral("全部关闭"));
        QObject::connect(off, &QAction::triggered, &menu, [act] {
            QVariantMap p;
            p.insert(QStringLiteral("on"), false);
            QVariant rv;
            Result<QVariant> r(rv);
            if (!act.view(QStringLiteral("plot.grid"), p, &r))
                act.message(QStringLiteral("网格线关闭失败"));
        });
        menu.exec(QCursor::pos());
        return Result<QVariant>(QVariant(true));
    });

    // 删除选中曲线：选中态是工作台数据（AppContext::selection），动作语义归 plot。
    commands->registerCommand(QStringLiteral("plot.series.removeSelected"),
                              [act](const QVariantMap &) -> Result<QVariant> {
                                  const context::Selection &selection = act.ctx->selection();
                                  const QString key = selection.ids.value(QStringLiteral("seriesKey")).toString();
                                  if (selection.kind != context::SelectionKind::Series || key.isEmpty())
                                  {
                                      act.message(QStringLiteral("未选中曲线"));
                                      return Result<QVariant>(QVariant(false));
                                  }
                                  QVariantMap p;
                                  p.insert(QStringLiteral("key"), key);
                                  if (!act.view(QStringLiteral("plot.series.remove"), p))
                                      act.message(QStringLiteral("删除曲线失败"));
                                  return Result<QVariant>(QVariant(true));
                              });

    installed = true;
    return true;
}

} // namespace nextpilot::plotscope::plot
