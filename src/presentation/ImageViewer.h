#pragma once

#include <QGraphicsView>

class QGraphicsPixmapItem;

namespace odontary::ui
{

class ImageViewer : public QGraphicsView
{
    Q_OBJECT
  public:
    explicit ImageViewer(QWidget* parent = nullptr);

    bool loadImage(const QString& path, QString* error);
    void clear();
    bool hasImage() const;
    QSize imageSize() const;
    double zoomFactor() const { return m_zoom; }

  public slots:
    void fitToWindow();
    void actualSize();
    void zoomIn();
    void zoomOut();

  signals:
    void zoomChanged(double factor);

  protected:
    void wheelEvent(QWheelEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

  private:
    void setZoom(double factor);

    QGraphicsScene* m_scene;
    QGraphicsPixmapItem* m_item = nullptr;
    double m_zoom = 1.0;
    bool m_fitMode = true;
};

} // namespace odontary::ui
