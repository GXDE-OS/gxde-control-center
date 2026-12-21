#pragma once

#include "monitor.h"
#include "wayland/waylandhelper.h"
#include <QDialog>
#include <QGuiApplication>
#include <QPainter>
#include <QScreen>
#include <QWindow>
#ifdef HAS_LAYER_SHELL
#include <LayerShellQt/window.h>
#endif

namespace dcc::display {

inline QScreen *screenForMonitor(const Monitor *monitor)
{
    if (!monitor)
        return QGuiApplication::primaryScreen();
    const auto screens = QGuiApplication::screens();
    for (auto *screen : screens)
        if (screen->name() == monitor->name())
            return screen;
    // XWayland and the compositor may use different connector names.
    for (auto *screen : screens)
        if (screen->geometry().topLeft() == monitor->rect().topLeft())
            return screen;
    return screens.size() == 1 || monitor->isPrimary() ? QGuiApplication::primaryScreen() : nullptr;
}

// A Wayland surface belongs to one output. Keep the other windows children
// of the modal dialog so Qt delivers input to them during exec().
class ScreenOverlay : public QDialog
{
public:
    explicit ScreenOverlay(QWidget *parent) : QDialog(parent) {}

protected:
    void cover(QScreen *screen, bool interactive)
    {
        QWidget *surface = m_surfaces.isEmpty() ? this : new QWidget(this, Qt::Window);
        m_surfaces.append(surface);
        const bool wayland = Wayland::isWaylandSession();
        Qt::WindowFlags flags = Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint;
        if (!wayland)
            flags |= Qt::X11BypassWindowManagerHint;
        surface->setWindowFlags(flags);
        surface->setAttribute(Qt::WA_TranslucentBackground);
        surface->setScreen(screen);
        surface->setGeometry(screen->geometry());
        connect(screen, &QScreen::geometryChanged, surface, [surface](const QRect &area) {
            surface->setGeometry(area);
        });
        connect(qGuiApp, &QGuiApplication::screenRemoved, this, [this, screen](QScreen *removed) {
            if (screen == removed)
                reject();
        });
        if (interactive)
            surface->setCursor(Qt::BlankCursor);
#ifdef HAS_LAYER_SHELL
        if (wayland) {
            surface->winId();
            using Layer = LayerShellQt::Window;
            if (auto *layer = Layer::get(surface->windowHandle())) {
                layer->setScope(interactive ? QStringLiteral("control-center-rotate")
                                             : QStringLiteral("control-center-recognize"));
                layer->setScreenConfiguration(Layer::ScreenFromQWindow);
                layer->setLayer(Layer::LayerOverlay);
                layer->setAnchors(Layer::Anchors(Layer::AnchorTop | Layer::AnchorBottom |
                                                 Layer::AnchorLeft | Layer::AnchorRight));
                layer->setExclusiveZone(-1);
                layer->setKeyboardInteractivity(interactive ? Layer::KeyboardInteractivityExclusive
                                                            : Layer::KeyboardInteractivityNone);
                layer->setCloseOnDismissed(false);
            }
        }
#else
        if (wayland)
            surface->setWindowState(Qt::WindowFullScreen);
#endif
        surface->installEventFilter(this);
    }

    void showEvent(QShowEvent *event) override
    {
        QDialog::showEvent(event);
        for (auto *surface : std::as_const(m_surfaces))
            if (surface != this)
                surface->show();
    }

    void hideEvent(QHideEvent *event) override
    {
        for (auto *surface : std::as_const(m_surfaces))
            if (surface != this)
                surface->hide();
        QDialog::hideEvent(event);
    }

    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (event->type() == QEvent::Paint) {
            auto *surface = static_cast<QWidget *>(object);
            QPainter painter(surface);
            paintOverlay(painter, surface);
            return true;
        }
        if (object != this && (event->type() == QEvent::MouseButtonRelease || event->type() == QEvent::KeyPress)) {
            QCoreApplication::sendEvent(this, event);
            return true;
        }
        return QDialog::eventFilter(object, event);
    }

    virtual void paintOverlay(QPainter &painter, QWidget *surface) = 0;
    QList<QWidget *> m_surfaces;
};

} // namespace dcc::display
