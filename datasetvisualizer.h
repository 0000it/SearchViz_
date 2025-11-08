#ifndef DATASETVISUALIZER_H
#define DATASETVISUALIZER_H

#include <QObject>
#include <QList>
#include <QVector>
#include <QColor>

class QGraphicsScene;
class QGraphicsView;
class QVariantAnimation;

class DatasetVisualizer : public QObject
{
    Q_OBJECT

public:
    explicit DatasetVisualizer(QObject *parent = nullptr);

    void setScene(QGraphicsScene *scene);
    void setView(QGraphicsView *view);

    void visualize(const QVector<int> &data, bool animate = true);
    void refresh(bool animate = false);
    void clear();
    void setBarHighlightColors(const QVector<QColor> &colors);
    void clearHighlights();

private:
    void stopAnimations();
    void render(bool animate);

    QGraphicsScene *m_scene;
    QGraphicsView *m_view;
    QList<QVariantAnimation*> m_activeAnimations;
    QVector<int> m_cachedData;
    QVector<QColor> m_customFillColors;
};

#endif // DATASETVISUALIZER_H

