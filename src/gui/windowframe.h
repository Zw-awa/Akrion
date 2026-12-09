#pragma once

#include <QAbstractNativeEventFilter>
#include <QObject>
#include <QPointer>
#include <QWindow>

namespace akrion::gui {
// Owns only desktop window behavior; plugin panels remain unaware of the frame.
class WindowFrame : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT
    Q_PROPERTY(QWindow *window READ window WRITE setWindow NOTIFY windowChanged)
    Q_PROPERTY(bool nativeResize READ nativeResize CONSTANT)
    Q_PROPERTY(QRectF titleArea MEMBER m_titleArea)
  public:
    explicit WindowFrame(QObject *parent = nullptr);
    ~WindowFrame() override;
    QWindow *window() const { return m_window; }
    void setWindow(QWindow *window);
    bool nativeResize() const;
    Q_INVOKABLE bool move();
    Q_INVOKABLE bool resize(int edges);
    Q_INVOKABLE void toggleMaximized();
    Q_INVOKABLE void systemMenu();

  signals:
    void windowChanged();

  protected:
    bool eventFilter(QObject *, QEvent *) override;
    bool nativeEventFilter(const QByteArray &, void *, qintptr *) override;

  private:
    void applyNativeFrame();
    QPointer<QWindow> m_window;
    WId m_id = 0;
    QRectF m_titleArea;
};
} // namespace akrion::gui
