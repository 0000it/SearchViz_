#ifndef SEARCHALGORITHMVISUALIZER_H
#define SEARCHALGORITHMVISUALIZER_H

#include <QObject>
#include <QColor>
#include <QTimer>
#include <QVector>
#include <QString>
#include <QElapsedTimer>

class DatasetVisualizer;

class SearchAlgorithmVisualizer : public QObject
{
    Q_OBJECT

public:
    enum class Algorithm {
        Linear,
        Binary,
        Interpolation,
        Fibonacci,
        Jump,
        Exponential,
        Hash,
        Block
    };

    struct Step {
        QVector<QColor> highlights;
        QString description;
        int comparisons = 0;
        int foundIndex = -1;
    };

    explicit SearchAlgorithmVisualizer(DatasetVisualizer *visualizer, QObject *parent = nullptr);

    void setDataset(const QVector<int> &data);
    void setTarget(int value);
    void setAlgorithm(Algorithm algorithm);
    void setPlaybackSpeed(int multiplier); // 1 - 10
    bool isPlaying() const;
    bool hasStepsPrepared() const;
    bool isFinished() const;
    bool hasRemainingSteps() const;

public slots:
    void play();
    void pause();
    void step();
    void reset();

signals:
    void comparisonsChanged(int value);
    void progressChanged(int current, int total);
    void descriptionChanged(const QString &description);
    void finished(bool found, int index);
    void playbackStateChanged(bool playing);
    void timeMeasured(double milliseconds);

private:
    struct Palette {
        QColor visitedColor = QColor(QStringLiteral("#95a5a6"));
        QColor activeColor = QColor(QStringLiteral("#f1c40f"));
        QColor foundColor = QColor(QStringLiteral("#27ae60"));
        QColor failColor = QColor(QStringLiteral("#e74c3c"));
        QColor rangeColor = QColor(QStringLiteral("#74b9ff"));
        QColor lowColor = QColor(QStringLiteral("#2980b9"));
        QColor highColor = QColor(QStringLiteral("#8e44ad"));
        QColor midColor = QColor(QStringLiteral("#e67e22"));
        QColor probeColor = QColor(QStringLiteral("#16a085"));
        QColor blockColor = QColor(QStringLiteral("#9b59b6"));
        QColor hashColor = QColor(QStringLiteral("#2c3e50"));
    };

    DatasetVisualizer *m_visualizer;
    QVector<int> m_data;
    QVector<Step> m_steps;
    Palette m_palette;
    Algorithm m_algorithm;
    int m_target;
    int m_currentIndex;
    int m_comparisons;
    double m_measuredTimeSeconds;
    bool m_stepsPrepared;
    int m_finalFoundIndex;

    QTimer *m_timer;
    int m_speedMultiplier;
    QElapsedTimer m_runtimeTimer;
    qint64 m_accumulatedRuntimeNs;
    bool m_runtimeActive;
    bool m_runtimeStarted;

    QVector<QColor> baseHighlights() const;
    void prepareSteps();
    void applyStep(const Step &step);
    void generateStepsForCurrentAlgorithm();
    int playbackIntervalMs() const;
    void resetRuntime();
    void startRuntimeIfNeeded();
    void pauseRuntime();
    double currentRuntimeSeconds() const;

    QVector<Step> buildLinearSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const;
    QVector<Step> buildBinarySteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const;
    QVector<Step> buildInterpolationSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const;
    QVector<Step> buildFibonacciSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const;
    QVector<Step> buildJumpSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const;
    QVector<Step> buildExponentialSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const;
    QVector<Step> buildHashSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const;
    QVector<Step> buildBlockSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const;

    static int clampIndex(int index, int size);
    static int safeModulo(int value, int modulo);
};

#endif // SEARCHALGORITHMVISUALIZER_H


