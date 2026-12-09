#include "windowframe.h"
#include <QCoreApplication>
#include <QCursor>
#include <QGuiApplication>
#include <QPlatformSurfaceEvent>
#include <QTimer>
#ifdef Q_OS_WIN
// clang-format off: Windows declarations must precede DWM declarations.
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
// clang-format on
#endif

namespace akrion::gui {
WindowFrame::WindowFrame(QObject *parent) : QObject(parent) {
    QCoreApplication::instance()->installNativeEventFilter(this);
}
WindowFrame::~WindowFrame() { QCoreApplication::instance()->removeNativeEventFilter(this); }
void WindowFrame::setWindow(QWindow *window) {
    if (m_window == window)
        return;
    if (m_window)
        m_window->removeEventFilter(this);
    m_window = window;
    m_id = 0;
    if (m_window) {
        m_window->installEventFilter(this);
        if (m_window->handle())
            applyNativeFrame();
    }
    emit windowChanged();
}
bool WindowFrame::nativeResize() const {
#ifdef Q_OS_WIN
    return QGuiApplication::platformName() == "windows";
#else
    return false;
#endif
}
bool WindowFrame::move() { return m_window && m_window->startSystemMove(); }
bool WindowFrame::resize(int edges) {
    return m_window && m_window->visibility() != QWindow::Maximized &&
           m_window->startSystemResize(Qt::Edges(edges));
}
void WindowFrame::toggleMaximized() {
    if (!m_window)
        return;
    if (m_window->visibility() == QWindow::Maximized)
        m_window->showNormal();
    else
        m_window->showMaximized();
}
bool WindowFrame::eventFilter(QObject *object, QEvent *event) {
    if (object == m_window && event->type() == QEvent::PlatformSurface) {
        const auto surface = static_cast<QPlatformSurfaceEvent *>(event);
        if (surface->surfaceEventType() == QPlatformSurfaceEvent::SurfaceCreated)
            QTimer::singleShot(0, this, &WindowFrame::applyNativeFrame);
        else
            m_id = 0;
    }
    return false;
}
void WindowFrame::applyNativeFrame() {
#ifdef Q_OS_WIN
    if (!m_window || !m_window->handle() || !nativeResize())
        return;
    m_id = m_window->winId();
    const auto hwnd = reinterpret_cast<HWND>(m_id);
    // Keep OS resize/snap/system-menu capabilities, but make the entire frame
    // client-drawn in WM_NCCALCSIZE. Never paint a second native caption.
    const auto style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    SetWindowLongPtrW(hwnd, GWL_STYLE,
                      style | WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX |
                          WS_MAXIMIZEBOX);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    const MARGINS margins{1, 1, 1, 1};
    DwmExtendFrameIntoClientArea(hwnd, &margins);
#endif
}
bool WindowFrame::nativeEventFilter(const QByteArray &, void *message, qintptr *result) {
#ifdef Q_OS_WIN
    const auto msg = static_cast<MSG *>(message);
    if (!m_window || !m_id || msg->hwnd != reinterpret_cast<HWND>(m_id))
        return false;
    if (msg->message == WM_NCCALCSIZE && msg->wParam) {
        auto rect = &reinterpret_cast<NCCALCSIZE_PARAMS *>(msg->lParam)->rgrc[0];
        if (IsZoomed(msg->hwnd)) {
            MONITORINFO monitor{sizeof(MONITORINFO)};
            if (GetMonitorInfoW(MonitorFromWindow(msg->hwnd, MONITOR_DEFAULTTONEAREST), &monitor))
                *rect = monitor.rcWork;
        }
        *result = 0;
        return true;
    }
    if (msg->message == WM_NCHITTEST) {
        *result = HTCLIENT;
        if (!IsZoomed(msg->hwnd) && m_window->visibility() != QWindow::FullScreen) {
            RECT rect{};
            GetWindowRect(msg->hwnd, &rect);
            const auto x = GET_X_LPARAM(msg->lParam), y = GET_Y_LPARAM(msg->lParam);
            const int border = qMax(4, qRound(6 * m_window->devicePixelRatio()));
            const bool left = x < rect.left + border, right = x >= rect.right - border;
            const bool top = y < rect.top + border, bottom = y >= rect.bottom - border;
            if (top)
                *result = left ? HTTOPLEFT : right ? HTTOPRIGHT : HTTOP;
            else if (bottom)
                *result = left ? HTBOTTOMLEFT : right ? HTBOTTOMRIGHT : HTBOTTOM;
            else if (left)
                *result = HTLEFT;
            else if (right)
                *result = HTRIGHT;
        }
        if (*result == HTCLIENT) {
            POINT position{GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam)};
            ScreenToClient(msg->hwnd, &position);
            if (m_titleArea.contains(QPointF(position.x, position.y) /
                                     m_window->devicePixelRatio()))
                *result = HTCAPTION;
        }
        return true;
    }
#else
    Q_UNUSED(message)
    Q_UNUSED(result)
#endif
    return false;
}
void WindowFrame::systemMenu() {
#ifdef Q_OS_WIN
    if (!m_window || !m_id)
        return;
    const auto hwnd = reinterpret_cast<HWND>(m_id);
    const auto menu = GetSystemMenu(hwnd, FALSE);
    const bool maximized = IsZoomed(hwnd);
    EnableMenuItem(menu, SC_RESTORE, MF_BYCOMMAND | (maximized ? MF_ENABLED : MF_GRAYED));
    EnableMenuItem(menu, SC_MAXIMIZE, MF_BYCOMMAND | (maximized ? MF_GRAYED : MF_ENABLED));
    EnableMenuItem(menu, SC_SIZE, MF_BYCOMMAND | (maximized ? MF_GRAYED : MF_ENABLED));
    EnableMenuItem(menu, SC_MOVE, MF_BYCOMMAND | (maximized ? MF_GRAYED : MF_ENABLED));
    POINT point{};
    GetCursorPos(&point);
    const auto command =
        TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, point.x, point.y, 0, hwnd, nullptr);
    if (command)
        PostMessageW(hwnd, WM_SYSCOMMAND, command, 0);
#endif
}
} // namespace akrion::gui
