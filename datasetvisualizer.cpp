#include "datasetvisualizer.h"

#include <QGraphicsLineItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsView>
#include <QLinearGradient>
#include <QTimer>
#include <QVariantAnimation>
#include <QEasingCurve>
#include <QPointer>

#include <algorithm>

namespace
{
constexpr qreal kDefaultSceneWidth = 820.0;
constexpr qreal kDefaultSceneHeight = 420.0;
constexpr qreal kMinimumSceneWidth = 620.0;
constexpr qreal kMinimumSceneHeight = 320.0;
constexpr int kBaseAnimationDuration = 420; // ms
constexpr int kAnimationStaggerMs = 28; // ms
}

DatasetVisualizer::DatasetVisualizer(QObject *parent)
    : QObject(parent)
    , m_scene(nullptr)
    , m_view(nullptr)
{
}

void DatasetVisualizer::setScene(QGraphicsScene *scene)
{
    m_scene = scene;

    if (m_scene) {
        m_scene->setSceneRect(0.0, 0.0, kDefaultSceneWidth, kDefaultSceneHeight);
    }
}

void DatasetVisualizer::setView(QGraphicsView *view)
{
    m_view = view;

    if (m_view) {
        m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    }
}

void DatasetVisualizer::visualize(const QVector<int> &data, bool animate)
{
    m_cachedData = data;
    m_customFillColors = QVector<QColor>(m_cachedData.size());
    render(animate);
}

void DatasetVisualizer::refresh(bool animate)
{
    if (m_cachedData.isEmpty()) {
        clear();
        return;
    }

    render(animate);
}

void DatasetVisualizer::clear()
{
    stopAnimations();
    m_cachedData.clear();
    m_customFillColors.clear();

    if (m_scene) {
        m_scene->clear();
        m_scene->setSceneRect(0.0, 0.0, kDefaultSceneWidth, kDefaultSceneHeight);
    }
}

void DatasetVisualizer::setBarHighlightColors(const QVector<QColor> &colors)
{
    m_customFillColors = colors;
    if (m_customFillColors.size() < m_cachedData.size()) {
        m_customFillColors.resize(m_cachedData.size());
    }
    render(false);
}

void DatasetVisualizer::clearHighlights()
{
    m_customFillColors = QVector<QColor>(m_cachedData.size());
    render(false);
}

void DatasetVisualizer::stopAnimations()
{
    for (QVariantAnimation *animation : m_activeAnimations) {
        if (animation) {
            animation->setProperty("cancelled", true);
            animation->stop();
            animation->deleteLater();
        }
    }

    m_activeAnimations.clear();
}

void DatasetVisualizer::render(bool animate)
{
    if (!m_scene) {
        return;
    }

    stopAnimations();
    m_scene->clear();

    if (m_cachedData.isEmpty()) {
        m_scene->setSceneRect(0.0, 0.0, kDefaultSceneWidth, kDefaultSceneHeight);
        return;
    }

    const QSize viewportSize = m_view ? m_view->viewport()->size() : QSize();
    const qreal fallbackWidth = std::max<qreal>(kDefaultSceneWidth, kMinimumSceneWidth);
    const qreal fallbackHeight = std::max<qreal>(kDefaultSceneHeight, kMinimumSceneHeight);

    const qreal viewWidth = viewportSize.width() > 0
        ? std::max<qreal>(viewportSize.width(), kMinimumSceneWidth)
        : fallbackWidth;
    const qreal viewHeight = viewportSize.height() > 0
        ? std::max<qreal>(viewportSize.height(), kMinimumSceneHeight)
        : fallbackHeight;

    const qreal sceneWidth = viewWidth;
    const qreal sceneHeight = viewHeight;

    m_scene->setSceneRect(0.0, 0.0, sceneWidth, sceneHeight);

    const qreal sidePadding = std::clamp(sceneWidth * 0.065, 24.0, 60.0);
    const qreal topMargin = std::clamp(sceneHeight * 0.12, 58.0, 96.0);
    const qreal bottomMargin = std::clamp(sceneHeight * 0.16, 62.0, 110.0);

    const qreal baselineY = sceneHeight - bottomMargin;
    const qreal availableWidth = std::max<qreal>(sceneWidth - 2.0 * sidePadding, 160.0);
    const qreal availableHeight = std::max<qreal>(sceneHeight - topMargin - bottomMargin, 96.0);

    const int dataCount = m_cachedData.size();
    const int maxValue = *std::max_element(m_cachedData.constBegin(), m_cachedData.constEnd());
    const int safeMax = maxValue > 0 ? maxValue : 1;

    qreal spacing = dataCount > 1
        ? std::clamp(availableWidth / static_cast<qreal>(dataCount) * 0.15, 2.4, 18.0)
        : 0.0;

    qreal barWidth = (availableWidth - spacing * (dataCount - 1)) / dataCount;
    const qreal minBarWidth = 3.5;
    const qreal maxBarWidth = std::clamp(sceneWidth * 0.08, 26.0, 52.0);

    if (barWidth < minBarWidth && dataCount > 1) {
        spacing = std::max<qreal>(spacing * 0.55, 1.4);
        barWidth = (availableWidth - spacing * (dataCount - 1)) / dataCount;
    }

    barWidth = std::clamp(barWidth, minBarWidth, maxBarWidth);

    const qreal contentWidth = barWidth * dataCount + spacing * (dataCount - 1);
    qreal startX = sidePadding + (availableWidth - contentWidth) / 2.0;
    startX = std::clamp(startX, sidePadding, sidePadding + std::max<qreal>(availableWidth - contentWidth, 0.0));

    // Frosted background panel
    const qreal panelX = sidePadding * 0.55;
    const qreal panelWidth = sceneWidth - panelX * 2.0;
    const qreal panelY = topMargin * 0.55;
    const qreal panelHeight = sceneHeight - panelY - bottomMargin * 0.55;

    QLinearGradient panelGradient(0.0, panelY, 0.0, panelY + panelHeight);
    panelGradient.setColorAt(0.0, QColor(255, 255, 255, 210));
    panelGradient.setColorAt(0.4, QColor(236, 244, 255, 205));
    panelGradient.setColorAt(1.0, QColor(224, 235, 250, 195));

    QGraphicsRectItem *panel = m_scene->addRect(panelX, panelY, panelWidth, panelHeight,
                                                QPen(QColor(255, 255, 255, 130), 1.5),
                                                QBrush(panelGradient));
    panel->setZValue(-1.0);
    panel->setPen(QPen(QColor(255, 255, 255, 140), 1.6));
    panel->setBrush(QBrush(panelGradient));

    QGraphicsLineItem *baseline = m_scene->addLine(panelX + 12.0, baselineY,
                                                   panelX + panelWidth - 12.0, baselineY,
                                                   QPen(QColor(189, 195, 199, 150), 1.2));
    baseline->setZValue(0.0);

    qreal currentX = startX;

    const QColor startColor(QStringLiteral("#4294D6"));
    const QColor endColor(QStringLiteral("#DE4273"));

    auto interpolateColor = [](const QColor &from, const QColor &to, qreal t) {
        t = std::clamp(t, 0.0, 1.0);
        const qreal r = from.redF() + (to.redF() - from.redF()) * t;
        const qreal g = from.greenF() + (to.greenF() - from.greenF()) * t;
        const qreal b = from.blueF() + (to.blueF() - from.blueF()) * t;
        return QColor::fromRgbF(r, g, b);
    };

    for (int i = 0; i < dataCount; ++i) {
        const int value = m_cachedData.at(i);
        const qreal ratio = static_cast<qreal>(value) / static_cast<qreal>(safeMax);
        const qreal targetHeight = std::max<qreal>(ratio * availableHeight, 9.0);

        const qreal paletteT = dataCount > 1 ? static_cast<qreal>(i) / static_cast<qreal>(dataCount - 1) : 0.0;
        QColor baseColor;

        if (i < m_customFillColors.size() && m_customFillColors.at(i).isValid()) {
            baseColor = m_customFillColors.at(i);
        } else {
            baseColor = interpolateColor(startColor, endColor, paletteT);
        }

        if (!baseColor.isValid()) {
            baseColor = interpolateColor(startColor, endColor, paletteT);
        }

        QColor fillColor = baseColor;
        fillColor.setAlphaF(0.85);

        QColor penColor = baseColor.lighter(180);
        penColor.setAlphaF(0.65);

        QGraphicsRectItem *barItem = m_scene->addRect(currentX, baselineY, barWidth, 0.0,
                                                      QPen(penColor, 1.1));
        barItem->setZValue(1.0);

        QColor outerTextColor = baseColor.darker(160);
        outerTextColor.setAlphaF(0.82);

        QGraphicsTextItem *labelItem = m_scene->addText(QString::number(value));
        QFont labelFont = labelItem->font();
        labelFont.setPointSize(9);
        labelFont.setWeight(QFont::DemiBold);
        labelItem->setFont(labelFont);
        labelItem->setDefaultTextColor(outerTextColor);
        labelItem->setOpacity(animate ? 0.0 : 1.0);
        labelItem->setZValue(2.0);

        const QRectF labelRect = labelItem->boundingRect();
        const qreal labelCenteredX = currentX + (barWidth - labelRect.width()) / 2.0;

        auto applyState = [=](qreal currentHeight) {
            const qreal currentY = baselineY - currentHeight;

            barItem->setRect(currentX, currentY, barWidth, currentHeight);
            barItem->setBrush(QBrush(fillColor));

            qreal labelY;
            QColor textColor = QColor(0, 0, 0, 235);

            if (currentHeight > labelRect.height() + 12.0) {
                labelY = currentY + 6.0;
            } else {
                labelY = currentY - labelRect.height() - 6.0;
                if (labelY < topMargin * 0.34) {
                    labelY = baselineY + 6.0;
                    textColor = outerTextColor;
                } else {
                    textColor = outerTextColor;
                }
            }

            labelItem->setPos(labelCenteredX, labelY);
            labelItem->setDefaultTextColor(textColor);
            labelItem->setOpacity(std::clamp(currentHeight / (targetHeight * 0.82), 0.0, 1.0));
        };

        if (animate) {
            auto animation = new QVariantAnimation(this);
            animation->setStartValue(0.0);
            animation->setEndValue(targetHeight);
            animation->setDuration(kBaseAnimationDuration + std::min(i, 12) * 22);
            animation->setEasingCurve(QEasingCurve::OutCubic);
            animation->setProperty("cancelled", false);

            connect(animation, &QVariantAnimation::valueChanged, this, [applyState](const QVariant &value) {
                applyState(value.toDouble());
            });

            connect(animation, &QVariantAnimation::finished, this, [this, animation]() {
                m_activeAnimations.removeAll(animation);
                animation->deleteLater();
            });

            m_activeAnimations.append(animation);

            const int delay = std::min(i, 18) * kAnimationStaggerMs;
            QPointer<QVariantAnimation> animationPtr(animation);
            QTimer::singleShot(delay, this, [animationPtr]() {
                if (animationPtr && !animationPtr->property("cancelled").toBool()) {
                    animationPtr->start();
                }
            });
        } else {
            applyState(targetHeight);
        }

        currentX += barWidth + spacing;
    }

    const QString titleText = QStringLiteral("随机生成的 %1 个数据").arg(dataCount);
    QGraphicsTextItem *titleItem = m_scene->addText(titleText);
    QFont titleFont = titleItem->font();
    titleFont.setPointSize(16);
    titleFont.setWeight(QFont::Bold);
    titleItem->setFont(titleFont);
    titleItem->setDefaultTextColor(QColor(52, 73, 94, 235));
    titleItem->setPos(panelX + 6.0, panelY - 38.0);
    titleItem->setZValue(3.0);
}

