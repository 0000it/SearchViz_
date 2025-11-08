#include "searchalgorithmvisualizer.h"

#include "datasetvisualizer.h"

#include <QtGlobal>
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
constexpr int kDefaultPlaybackInterval = 720; // ms
constexpr int kPlaybackStep = 62; // ms per speed notch
}

SearchAlgorithmVisualizer::SearchAlgorithmVisualizer(DatasetVisualizer *visualizer, QObject *parent)
    : QObject(parent)
    , m_visualizer(visualizer)
    , m_algorithm(Algorithm::Linear)
    , m_target(0)
    , m_currentIndex(-1)
    , m_comparisons(0)
    , m_measuredTimeSeconds(0.0)
    , m_stepsPrepared(false)
    , m_finalFoundIndex(-1)
    , m_timer(new QTimer(this))
    , m_speedMultiplier(5)
    , m_accumulatedRuntimeNs(0)
    , m_runtimeActive(false)
    , m_runtimeStarted(false)
{
    if (m_timer) {
        m_timer->setTimerType(Qt::PreciseTimer);
        connect(m_timer, &QTimer::timeout, this, &SearchAlgorithmVisualizer::step);
    }
}

void SearchAlgorithmVisualizer::setDataset(const QVector<int> &data)
{
    pause();
    m_data = data;
    m_stepsPrepared = false;
    m_finalFoundIndex = -1;
    m_currentIndex = -1;
    m_comparisons = 0;
    m_measuredTimeSeconds = 0.0;
    m_steps.clear();
    resetRuntime();

    if (m_visualizer) {
        m_visualizer->visualize(m_data, false);
        m_visualizer->clearHighlights();
    }
}

void SearchAlgorithmVisualizer::setTarget(int value)
{
    if (m_target == value) {
        return;
    }

    pause();
    m_target = value;
    m_stepsPrepared = false;
    m_currentIndex = -1;
    m_finalFoundIndex = -1;
    resetRuntime();
}

void SearchAlgorithmVisualizer::setAlgorithm(SearchAlgorithmVisualizer::Algorithm algorithm)
{
    if (m_algorithm == algorithm) {
        return;
    }

    pause();
    m_algorithm = algorithm;
    m_stepsPrepared = false;
    m_currentIndex = -1;
    m_finalFoundIndex = -1;
    resetRuntime();
}

void SearchAlgorithmVisualizer::setPlaybackSpeed(int multiplier)
{
    m_speedMultiplier = std::clamp(multiplier, 1, 10);
    if (m_timer && m_timer->isActive()) {
        m_timer->setInterval(playbackIntervalMs());
    }
}

bool SearchAlgorithmVisualizer::isPlaying() const
{
    return m_timer && m_timer->isActive();
}

bool SearchAlgorithmVisualizer::hasStepsPrepared() const
{
    return m_stepsPrepared && !m_steps.isEmpty();
}

bool SearchAlgorithmVisualizer::isFinished() const
{
    if (!m_stepsPrepared || m_steps.isEmpty()) {
        return false;
    }
    return m_currentIndex + 1 >= m_steps.size();
}

bool SearchAlgorithmVisualizer::hasRemainingSteps() const
{
    if (!m_stepsPrepared || m_steps.isEmpty()) {
        return false;
    }
    return m_currentIndex + 1 < m_steps.size();
}

void SearchAlgorithmVisualizer::play()
{
    if (isPlaying()) {
        return;
    }

    if (!m_stepsPrepared) {
        prepareSteps();
    }

    if (m_steps.isEmpty()) {
        return;
    }

    m_timer->start(playbackIntervalMs());
    emit playbackStateChanged(true);

    if (m_currentIndex < 0) {
        step();
    }
}

void SearchAlgorithmVisualizer::pause()
{
    if (m_timer && m_timer->isActive()) {
        m_timer->stop();
        emit playbackStateChanged(false);
    }
    pauseRuntime();
}

void SearchAlgorithmVisualizer::step()
{
    if (!m_stepsPrepared) {
        prepareSteps();
        if (!m_stepsPrepared) {
            return;
        }
    }

    if (m_steps.isEmpty()) {
        pause();
        return;
    }

    if (m_currentIndex + 1 >= m_steps.size()) {
        m_measuredTimeSeconds = currentRuntimeSeconds();
        pause();
        emit finished(m_finalFoundIndex >= 0, m_finalFoundIndex);
        emit timeMeasured(m_measuredTimeSeconds);
        return;
    }

    ++m_currentIndex;

    startRuntimeIfNeeded();

    const Step &stepData = m_steps.at(m_currentIndex);
    applyStep(stepData);

    emit progressChanged(m_currentIndex + 1, m_steps.size());
    m_measuredTimeSeconds = currentRuntimeSeconds();
    emit timeMeasured(m_measuredTimeSeconds);

    if (m_currentIndex + 1 >= m_steps.size()) {
        pause();
        m_measuredTimeSeconds = currentRuntimeSeconds();
        emit finished(m_finalFoundIndex >= 0, m_finalFoundIndex);
        emit timeMeasured(m_measuredTimeSeconds);
    }
}

void SearchAlgorithmVisualizer::reset()
{
    pause();
    m_steps.clear();
    m_stepsPrepared = false;
    m_currentIndex = -1;
    m_comparisons = 0;
    m_finalFoundIndex = -1;
    m_measuredTimeSeconds = 0.0;
    resetRuntime();

    if (m_visualizer && !m_data.isEmpty()) {
        m_visualizer->visualize(m_data, false);
        m_visualizer->clearHighlights();
    }

    emit comparisonsChanged(0);
    emit progressChanged(0, 0);
    emit descriptionChanged(QStringLiteral("已重置，等待新的查找任务"));
    emit timeMeasured(0.0);
}

QVector<QColor> SearchAlgorithmVisualizer::baseHighlights() const
{
    return QVector<QColor>(m_data.size());
}

void SearchAlgorithmVisualizer::prepareSteps()
{
    if (m_data.isEmpty()) {
        m_steps.clear();
        m_stepsPrepared = false;
        m_currentIndex = -1;
        m_comparisons = 0;
        m_finalFoundIndex = -1;
        m_measuredTimeSeconds = 0.0;
        resetRuntime();
        emit comparisonsChanged(0);
        emit progressChanged(0, 0);
        emit descriptionChanged(QStringLiteral("数据集为空，无法执行查找"));
        emit timeMeasured(0.0);
        return;
    }

    generateStepsForCurrentAlgorithm();

    m_stepsPrepared = true;
    m_currentIndex = -1;
    m_comparisons = 0;
    resetRuntime();

    if (m_visualizer) {
        m_visualizer->clearHighlights();
    }

    emit comparisonsChanged(0);
    emit progressChanged(0, m_steps.size());
    emit descriptionChanged(QStringLiteral("算法步骤准备完成，准备执行"));
    emit timeMeasured(m_measuredTimeSeconds);
}

void SearchAlgorithmVisualizer::applyStep(const SearchAlgorithmVisualizer::Step &step)
{
    if (m_visualizer) {
        if (step.highlights.size() == m_data.size()) {
            m_visualizer->setBarHighlightColors(step.highlights);
        } else {
            QVector<QColor> highlights = baseHighlights();
            const int count = std::min(step.highlights.size(), highlights.size());
            for (int i = 0; i < count; ++i) {
                if (step.highlights.at(i).isValid()) {
                    highlights[i] = step.highlights.at(i);
                }
            }
            m_visualizer->setBarHighlightColors(highlights);
        }
    }

    m_comparisons = step.comparisons;
    emit comparisonsChanged(m_comparisons);
    emit descriptionChanged(step.description);
}

void SearchAlgorithmVisualizer::generateStepsForCurrentAlgorithm()
{
    int totalComparisons = 0;
    int foundIndex = -1;
    double elapsedMs = 0.0;
    QVector<Step> generatedSteps;

    switch (m_algorithm) {
    case Algorithm::Linear:
        generatedSteps = buildLinearSteps(totalComparisons, foundIndex, elapsedMs);
        break;
    case Algorithm::Binary:
        generatedSteps = buildBinarySteps(totalComparisons, foundIndex, elapsedMs);
        break;
    case Algorithm::Interpolation:
        generatedSteps = buildInterpolationSteps(totalComparisons, foundIndex, elapsedMs);
        break;
    case Algorithm::Fibonacci:
        generatedSteps = buildFibonacciSteps(totalComparisons, foundIndex, elapsedMs);
        break;
    case Algorithm::Jump:
        generatedSteps = buildJumpSteps(totalComparisons, foundIndex, elapsedMs);
        break;
    case Algorithm::Exponential:
        generatedSteps = buildExponentialSteps(totalComparisons, foundIndex, elapsedMs);
        break;
    case Algorithm::Hash:
        generatedSteps = buildHashSteps(totalComparisons, foundIndex, elapsedMs);
        break;
    case Algorithm::Block:
        generatedSteps = buildBlockSteps(totalComparisons, foundIndex, elapsedMs);
        break;
    }

    m_steps = generatedSteps;
    m_measuredTimeSeconds = 0.0;
    m_finalFoundIndex = foundIndex;
    m_comparisons = 0;
}

int SearchAlgorithmVisualizer::playbackIntervalMs() const
{
    const int interval = kDefaultPlaybackInterval - (m_speedMultiplier - 1) * kPlaybackStep;
    return std::max(70, interval);
}

QVector<SearchAlgorithmVisualizer::Step> SearchAlgorithmVisualizer::buildLinearSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const
{
    QVector<Step> steps;
    totalComparisons = 0;
    foundIndex = -1;

    if (m_data.isEmpty()) {
        elapsedMs = 0.0;
        return steps;
    }

    QElapsedTimer timer;
    timer.start();

    for (int i = 0; i < m_data.size(); ++i) {
        QVector<QColor> highlights = baseHighlights();
        for (int j = 0; j < i; ++j) {
            highlights[j] = m_palette.visitedColor;
        }

        highlights[i] = m_palette.activeColor;
        ++totalComparisons;

        Step step;
        step.highlights = highlights;
        step.comparisons = totalComparisons;
        step.description = QStringLiteral("比较索引 %1 的值 %2 与目标值 %3").arg(i).arg(m_data.at(i)).arg(m_target);
        steps.append(step);

        if (m_data.at(i) == m_target) {
            highlights = baseHighlights();
            for (int j = 0; j < i; ++j) {
                highlights[j] = m_palette.visitedColor;
            }
            highlights[i] = m_palette.foundColor;

            Step foundStep;
            foundStep.highlights = highlights;
            foundStep.comparisons = totalComparisons;
            foundStep.description = QStringLiteral("在索引 %1 找到目标值 %2").arg(i).arg(m_target);
            foundStep.foundIndex = i;
            steps.append(foundStep);
            foundIndex = i;
            break;
        }
    }

    if (foundIndex == -1) {
        QVector<QColor> highlights = baseHighlights();
        for (int i = 0; i < m_data.size(); ++i) {
            highlights[i] = m_palette.visitedColor;
        }

        Step notFound;
        notFound.highlights = highlights;
        notFound.comparisons = totalComparisons;
        notFound.description = QStringLiteral("未在线性查找中找到目标值 %1").arg(m_target);
        steps.append(notFound);
    }

    elapsedMs = timer.nsecsElapsed() / 1'000'000.0;
    return steps;
}

QVector<SearchAlgorithmVisualizer::Step> SearchAlgorithmVisualizer::buildBinarySteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const
{
    QVector<Step> steps;
    totalComparisons = 0;
    foundIndex = -1;

    if (m_data.isEmpty()) {
        elapsedMs = 0.0;
        return steps;
    }

    if (!std::is_sorted(m_data.constBegin(), m_data.constEnd())) {
        Step step;
        step.highlights = baseHighlights();
        step.description = QStringLiteral("二分查找需要有序数据，请先对数据排序");
        step.comparisons = 0;
        steps.append(step);
        elapsedMs = 0.0;
        return steps;
    }

    QVector<bool> visited(m_data.size(), false);
    QElapsedTimer timer;
    timer.start();

    int left = 0;
    int right = m_data.size() - 1;

    while (left <= right) {
        int mid = left + (right - left) / 2;
        ++totalComparisons;

        QVector<QColor> highlights = baseHighlights();

        for (int i = 0; i < m_data.size(); ++i) {
            if (visited.at(i)) {
                highlights[i] = m_palette.visitedColor;
            }
        }

        for (int i = left; i <= right; ++i) {
            highlights[i] = m_palette.rangeColor;
        }

        highlights[left] = m_palette.lowColor;
        highlights[right] = m_palette.highColor;
        highlights[mid] = m_palette.midColor;

        Step step;
        step.highlights = highlights;
        step.comparisons = totalComparisons;
        step.description = QStringLiteral("比较中位索引 %1 的值 %2 与目标值 %3").arg(mid).arg(m_data.at(mid)).arg(m_target);
        steps.append(step);

        if (m_data.at(mid) == m_target) {
            highlights[mid] = m_palette.foundColor;
            Step foundStep = step;
            foundStep.highlights = highlights;
            foundStep.description = QStringLiteral("在索引 %1 找到目标值 %2").arg(mid).arg(m_target);
            foundStep.foundIndex = mid;
            steps.append(foundStep);
            foundIndex = mid;
            break;
        }

        if (m_data.at(mid) < m_target) {
            for (int i = left; i <= mid; ++i) {
                visited[i] = true;
            }
            left = mid + 1;
        } else {
            for (int i = mid; i <= right; ++i) {
                visited[i] = true;
            }
            right = mid - 1;
        }
    }

    if (foundIndex == -1) {
        QVector<QColor> highlights = baseHighlights();
        for (int i = 0; i < m_data.size(); ++i) {
            if (visited.at(i)) {
                highlights[i] = m_palette.visitedColor;
            }
        }
        Step notFound;
        notFound.highlights = highlights;
        notFound.comparisons = totalComparisons;
        notFound.description = QStringLiteral("二分查找未找到目标值 %1").arg(m_target);
        steps.append(notFound);
    }

    elapsedMs = timer.nsecsElapsed() / 1'000'000.0;
    return steps;
}

QVector<SearchAlgorithmVisualizer::Step> SearchAlgorithmVisualizer::buildInterpolationSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const
{
    QVector<Step> steps;
    totalComparisons = 0;
    foundIndex = -1;

    if (m_data.isEmpty()) {
        elapsedMs = 0.0;
        return steps;
    }

    if (!std::is_sorted(m_data.constBegin(), m_data.constEnd())) {
        Step step;
        step.highlights = baseHighlights();
        step.description = QStringLiteral("插值查找需要有序数据，请先对数据排序");
        step.comparisons = 0;
        steps.append(step);
        elapsedMs = 0.0;
        return steps;
    }

    QElapsedTimer timer;
    timer.start();
    QVector<bool> visited(m_data.size(), false);

    int low = 0;
    int high = m_data.size() - 1;

    while (low <= high && m_target >= m_data.at(low) && m_target <= m_data.at(high)) {
        if (low == high) {
            ++totalComparisons;
            QVector<QColor> highlights = baseHighlights();
            highlights[low] = m_palette.activeColor;
            Step step;
            step.highlights = highlights;
            step.comparisons = totalComparisons;
            step.description = QStringLiteral("检查索引 %1").arg(low);
            steps.append(step);

            if (m_data.at(low) == m_target) {
                highlights[low] = m_palette.foundColor;
                Step foundStep = step;
                foundStep.highlights = highlights;
                foundStep.description = QStringLiteral("在索引 %1 找到目标值 %2").arg(low).arg(m_target);
                foundStep.foundIndex = low;
                steps.append(foundStep);
                foundIndex = low;
            }
            break;
        }

        const int rangeDiff = m_data.at(high) - m_data.at(low);
        if (rangeDiff == 0) {
            break;
        }

        int pos = low + static_cast<int>(
            ((static_cast<double>(m_target - m_data.at(low))) /
            rangeDiff) * (high - low));
        pos = clampIndex(pos, m_data.size());

        ++totalComparisons;

        QVector<QColor> highlights = baseHighlights();
        for (int i = 0; i < m_data.size(); ++i) {
            if (visited.at(i)) {
                highlights[i] = m_palette.visitedColor;
            }
        }

        for (int i = low; i <= high; ++i) {
            highlights[i] = m_palette.rangeColor;
        }

        highlights[low] = m_palette.lowColor;
        highlights[high] = m_palette.highColor;
        highlights[pos] = m_palette.midColor;

        Step step;
        step.highlights = highlights;
        step.comparisons = totalComparisons;
        step.description = QStringLiteral("估算位置 %1 的值 %2 与目标值 %3").arg(pos).arg(m_data.at(pos)).arg(m_target);
        steps.append(step);

        if (m_data.at(pos) == m_target) {
            highlights[pos] = m_palette.foundColor;
            Step foundStep = step;
            foundStep.highlights = highlights;
            foundStep.description = QStringLiteral("插值查找在索引 %1 找到目标值 %2").arg(pos).arg(m_target);
            foundStep.foundIndex = pos;
            steps.append(foundStep);
            foundIndex = pos;
            break;
        }

        if (m_data.at(pos) < m_target) {
            for (int i = low; i <= pos; ++i) {
                visited[i] = true;
            }
            low = pos + 1;
        } else {
            for (int i = pos; i <= high; ++i) {
                visited[i] = true;
            }
            high = pos - 1;
        }
    }

    if (foundIndex == -1) {
        QVector<QColor> highlights = baseHighlights();
        for (int i = 0; i < m_data.size(); ++i) {
            if (visited.at(i)) {
                highlights[i] = m_palette.visitedColor;
            }
        }
        Step notFound;
        notFound.highlights = highlights;
        notFound.comparisons = totalComparisons;
        notFound.description = QStringLiteral("插值查找未找到目标值 %1").arg(m_target);
        steps.append(notFound);
    }

    elapsedMs = timer.nsecsElapsed() / 1'000'000.0;
    return steps;
}

QVector<SearchAlgorithmVisualizer::Step> SearchAlgorithmVisualizer::buildFibonacciSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const
{
    QVector<Step> steps;
    totalComparisons = 0;
    foundIndex = -1;

    if (m_data.isEmpty()) {
        elapsedMs = 0.0;
        return steps;
    }

    if (!std::is_sorted(m_data.constBegin(), m_data.constEnd())) {
        Step step;
        step.highlights = baseHighlights();
        step.description = QStringLiteral("斐波那契查找需要有序数据，请先对数据排序");
        step.comparisons = 0;
        steps.append(step);
        elapsedMs = 0.0;
        return steps;
    }

    QElapsedTimer timer;
    timer.start();

    const int n = m_data.size();
    int fibMm2 = 0;
    int fibMm1 = 1;
    int fibM = fibMm2 + fibMm1;

    while (fibM < n) {
        fibMm2 = fibMm1;
        fibMm1 = fibM;
        fibM = fibMm2 + fibMm1;
    }

    int offset = -1;
    QVector<bool> visited(n, false);
    bool appendedNotFoundStep = false;

    while (fibM > 1) {
        int i = std::min(offset + fibMm2, n - 1);
        ++totalComparisons;

        QVector<QColor> highlights = baseHighlights();
        for (int idx = 0; idx < n; ++idx) {
            if (visited.at(idx)) {
                highlights[idx] = m_palette.visitedColor;
            }
        }

        const int rangeStart = offset + 1;
        const int rangeEnd = std::min(offset + fibM, n - 1);
        for (int idx = std::max(0, rangeStart); idx <= rangeEnd; ++idx) {
            highlights[idx] = m_palette.rangeColor;
        }

        if (offset >= 0) {
            highlights[offset] = m_palette.lowColor;
        }
        highlights[i] = m_palette.midColor;

        Step step;
        step.highlights = highlights;
        step.comparisons = totalComparisons;
        step.description = QStringLiteral("斐波那契比较索引 %1 的值 %2 与目标值 %3").arg(i).arg(m_data.at(i)).arg(m_target);
        steps.append(step);

        if (m_data.at(i) == m_target) {
            highlights[i] = m_palette.foundColor;
            Step foundStep = step;
            foundStep.highlights = highlights;
            foundStep.description = QStringLiteral("在索引 %1 找到目标值 %2").arg(i).arg(m_target);
            foundStep.foundIndex = i;
            steps.append(foundStep);
            foundIndex = i;
            break;
        }

        if (m_data.at(i) < m_target) {
            for (int idx = offset + 1; idx <= i; ++idx) {
                if (idx >= 0 && idx < n) {
                    visited[idx] = true;
                }
            }
            fibM = fibMm1;
            fibMm1 = fibMm2;
            fibMm2 = fibM - fibMm1;
            offset = i;
        } else {
            for (int idx = i; idx <= offset + fibM && idx < n; ++idx) {
                if (idx >= 0 && idx < n) {
                    visited[idx] = true;
                }
            }
            fibM = fibMm2;
            fibMm1 = fibMm1 - fibMm2;
            fibMm2 = fibM - fibMm1;
        }
    }

    if (foundIndex == -1 && fibMm1 && offset + 1 < n) {
        ++totalComparisons;
        int idx = offset + 1;

        QVector<QColor> highlights = baseHighlights();
        for (int j = 0; j < n; ++j) {
            if (visited.at(j)) {
                highlights[j] = m_palette.visitedColor;
            }
        }

        highlights[idx] = m_palette.activeColor;

        Step finalCheck;
        finalCheck.highlights = highlights;
        finalCheck.comparisons = totalComparisons;
        finalCheck.description = QStringLiteral("最终检查索引 %1 的值 %2").arg(idx).arg(m_data.at(idx));
        steps.append(finalCheck);

        if (m_data.at(idx) == m_target) {
            highlights[idx] = m_palette.foundColor;
            Step foundStep = finalCheck;
            foundStep.highlights = highlights;
            foundStep.description = QStringLiteral("在索引 %1 找到目标值 %2").arg(idx).arg(m_target);
            foundStep.foundIndex = idx;
            steps.append(foundStep);
            foundIndex = idx;
        } else {
            highlights[idx] = m_palette.visitedColor;
            Step notFound = finalCheck;
            notFound.highlights = highlights;
            notFound.description = QStringLiteral("斐波那契查找未找到目标值 %1").arg(m_target);
            steps.append(notFound);
            appendedNotFoundStep = true;
        }
    }

    if (foundIndex == -1 && !steps.isEmpty() && !appendedNotFoundStep) {
        QVector<QColor> highlights = baseHighlights();
        for (int j = 0; j < n; ++j) {
            if (visited.at(j)) {
                highlights[j] = m_palette.visitedColor;
            }
        }
        Step notFound;
        notFound.highlights = highlights;
        notFound.comparisons = totalComparisons;
        notFound.description = QStringLiteral("斐波那契查找未找到目标值 %1").arg(m_target);
        steps.append(notFound);
    }

    elapsedMs = timer.nsecsElapsed() / 1'000'000.0;
    return steps;
}

QVector<SearchAlgorithmVisualizer::Step> SearchAlgorithmVisualizer::buildJumpSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const
{
    QVector<Step> steps;
    totalComparisons = 0;
    foundIndex = -1;

    if (m_data.isEmpty()) {
        elapsedMs = 0.0;
        return steps;
    }

    if (!std::is_sorted(m_data.constBegin(), m_data.constEnd())) {
        Step step;
        step.highlights = baseHighlights();
        step.description = QStringLiteral("跳跃查找需要有序数据，请先对数据排序");
        step.comparisons = 0;
        steps.append(step);
        elapsedMs = 0.0;
        return steps;
    }

    QElapsedTimer timer;
    timer.start();

    const int n = m_data.size();
    const int blockSize = std::max(1, static_cast<int>(std::sqrt(n)));
    int prev = 0;
    int stepIndex = blockSize;
    QVector<bool> visited(n, false);

    while (prev < n && m_data.at(std::min(stepIndex, n) - 1) < m_target) {
        QVector<QColor> highlights = baseHighlights();
        for (int i = 0; i < prev; ++i) {
            highlights[i] = m_palette.visitedColor;
        }
        for (int idx = prev; idx < std::min(stepIndex, n); ++idx) {
            highlights[idx] = m_palette.blockColor;
        }
        ++totalComparisons;
        Step step;
        step.highlights = highlights;
        step.comparisons = totalComparisons;
        step.description = QStringLiteral("跳跃到区间 [%1, %2) - 区间最大值 %3 小于目标值 %4")
            .arg(prev)
            .arg(std::min(stepIndex, n))
            .arg(m_data.at(std::min(stepIndex, n) - 1))
            .arg(m_target);
        steps.append(step);

        for (int i = prev; i < std::min(stepIndex, n); ++i) {
            visited[i] = true;
        }

        prev = stepIndex;
        stepIndex += blockSize;
        if (prev >= n) {
            break;
        }
    }

    int left = prev;
    int right = std::min(stepIndex, n);

    QVector<QColor> highlights = baseHighlights();
    for (int i = 0; i < left; ++i) {
        highlights[i] = m_palette.visitedColor;
    }
    for (int i = left; i < right; ++i) {
        highlights[i] = m_palette.rangeColor;
    }

    if (left < n) {
        highlights[left] = m_palette.lowColor;
    }
    if (right - 1 < n && right - 1 >= 0) {
        highlights[right - 1] = m_palette.highColor;
    }

    Step blockStep;
    blockStep.highlights = highlights;
    blockStep.comparisons = totalComparisons;
    blockStep.description = QStringLiteral("在线性搜索区间 [%1, %2)").arg(left).arg(right);
    steps.append(blockStep);

    for (int i = left; i < right; ++i) {
        QVector<QColor> localHighlights = baseHighlights();
        for (int j = 0; j < left; ++j) {
            localHighlights[j] = m_palette.visitedColor;
        }
        for (int j = left; j < right; ++j) {
            localHighlights[j] = m_palette.rangeColor;
        }
        localHighlights[i] = m_palette.activeColor;

        ++totalComparisons;

        Step step;
        step.highlights = localHighlights;
        step.comparisons = totalComparisons;
        step.description = QStringLiteral("线性检查索引 %1 的值 %2").arg(i).arg(m_data.at(i));
        steps.append(step);

        if (m_data.at(i) == m_target) {
            localHighlights[i] = m_palette.foundColor;
            Step foundStep = step;
            foundStep.highlights = localHighlights;
            foundStep.description = QStringLiteral("在索引 %1 找到目标值 %2").arg(i).arg(m_target);
            foundStep.foundIndex = i;
            steps.append(foundStep);
            foundIndex = i;
            break;
        }

        if (m_data.at(i) > m_target) {
            Step stopStep = step;
            stopStep.description = QStringLiteral("跳跃查找停止，索引 %1 的值 %2 超过目标 %3").arg(i).arg(m_data.at(i)).arg(m_target);
            steps.append(stopStep);
            break;
        }
    }

    if (foundIndex == -1) {
        QVector<QColor> finalHighlights = baseHighlights();
        for (int i = 0; i < n; ++i) {
            if (visited.at(i) || (i >= left && i < right)) {
                finalHighlights[i] = m_palette.visitedColor;
            }
        }
        Step notFound;
        notFound.highlights = finalHighlights;
        notFound.comparisons = totalComparisons;
        notFound.description = QStringLiteral("跳跃查找未找到目标值 %1").arg(m_target);
        steps.append(notFound);
    }

    elapsedMs = timer.nsecsElapsed() / 1'000'000.0;
    return steps;
}

QVector<SearchAlgorithmVisualizer::Step> SearchAlgorithmVisualizer::buildExponentialSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const
{
    QVector<Step> steps;
    totalComparisons = 0;
    foundIndex = -1;

    if (m_data.isEmpty()) {
        elapsedMs = 0.0;
        return steps;
    }

    if (!std::is_sorted(m_data.constBegin(), m_data.constEnd())) {
        Step step;
        step.highlights = baseHighlights();
        step.description = QStringLiteral("指数查找需要有序数据，请先对数据排序");
        step.comparisons = 0;
        steps.append(step);
        elapsedMs = 0.0;
        return steps;
    }

    QElapsedTimer timer;
    timer.start();

    int n = m_data.size();

    if (m_data.first() == m_target) {
        QVector<QColor> highlights = baseHighlights();
        highlights[0] = m_palette.foundColor;
        Step step;
        step.highlights = highlights;
        step.comparisons = 1;
        step.description = QStringLiteral("指数查找在首元素找到目标值 %1").arg(m_target);
        step.foundIndex = 0;
        steps.append(step);
        totalComparisons = 1;
        foundIndex = 0;
        elapsedMs = timer.nsecsElapsed() / 1'000'000.0;
        return steps;
    }

    int bound = 1;
    while (bound < n && m_data.at(bound) < m_target) {
        QVector<QColor> highlights = baseHighlights();
        for (int i = 0; i <= bound; ++i) {
            highlights[i] = m_palette.visitedColor;
        }
        highlights[bound] = m_palette.probeColor;

        ++totalComparisons;
        Step step;
        step.highlights = highlights;
        step.comparisons = totalComparisons;
        step.description = QStringLiteral("指数扩展到索引 %1 的值 %2，仍小于目标 %3").arg(bound).arg(m_data.at(bound)).arg(m_target);
        steps.append(step);

        bound *= 2;
    }

    int left = bound / 2;
    int right = std::min(bound, n - 1);

    QVector<QColor> highlights = baseHighlights();
    for (int i = 0; i < left; ++i) {
        highlights[i] = m_palette.visitedColor;
    }
    for (int i = left; i <= right; ++i) {
        highlights[i] = m_palette.rangeColor;
    }
    highlights[left] = m_palette.lowColor;
    highlights[right] = m_palette.highColor;

    Step rangeStep;
    rangeStep.highlights = highlights;
    rangeStep.comparisons = totalComparisons;
    rangeStep.description = QStringLiteral("在区间 [%1, %2] 内执行二分查找").arg(left).arg(right);
    steps.append(rangeStep);

    // Local binary search steps
    int localLeft = left;
    int localRight = right;

    while (localLeft <= localRight) {
        int mid = localLeft + (localRight - localLeft) / 2;
        ++totalComparisons;

        QVector<QColor> binaryHighlights = baseHighlights();
        for (int i = 0; i < left; ++i) {
            binaryHighlights[i] = m_palette.visitedColor;
        }
        for (int i = localLeft; i <= localRight; ++i) {
            binaryHighlights[i] = m_palette.rangeColor;
        }
        binaryHighlights[localLeft] = m_palette.lowColor;
        binaryHighlights[localRight] = m_palette.highColor;
        binaryHighlights[mid] = m_palette.midColor;

        Step step;
        step.highlights = binaryHighlights;
        step.comparisons = totalComparisons;
        step.description = QStringLiteral("指数查找二分阶段比较索引 %1 的值 %2").arg(mid).arg(m_data.at(mid));
        steps.append(step);

        if (m_data.at(mid) == m_target) {
            binaryHighlights[mid] = m_palette.foundColor;
            Step foundStep = step;
            foundStep.highlights = binaryHighlights;
            foundStep.description = QStringLiteral("指数查找找到目标值 %1，索引 %2").arg(m_target).arg(mid);
            foundStep.foundIndex = mid;
            steps.append(foundStep);
            foundIndex = mid;
            break;
        }

        if (m_data.at(mid) < m_target) {
            for (int i = localLeft; i <= mid; ++i) {
                if (binaryHighlights.at(i) == m_palette.rangeColor) {
                    binaryHighlights[i] = m_palette.visitedColor;
                }
            }
            localLeft = mid + 1;
        } else {
            for (int i = mid; i <= localRight; ++i) {
                if (binaryHighlights.at(i) == m_palette.rangeColor) {
                    binaryHighlights[i] = m_palette.visitedColor;
                }
            }
            localRight = mid - 1;
        }
    }

    if (foundIndex == -1) {
        QVector<QColor> finalHighlights = baseHighlights();
        for (int i = 0; i < std::min(bound, n); ++i) {
            finalHighlights[i] = m_palette.visitedColor;
        }

        Step notFound;
        notFound.highlights = finalHighlights;
        notFound.comparisons = totalComparisons;
        notFound.description = QStringLiteral("指数查找未找到目标值 %1").arg(m_target);
        steps.append(notFound);
    }

    elapsedMs = timer.nsecsElapsed() / 1'000'000.0;
    return steps;
}

QVector<SearchAlgorithmVisualizer::Step> SearchAlgorithmVisualizer::buildHashSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const
{
    QVector<Step> steps;
    totalComparisons = 0;
    foundIndex = -1;

    if (m_data.isEmpty()) {
        elapsedMs = 0.0;
        return steps;
    }

    QElapsedTimer timer;
    timer.start();

    const int tableSize = m_data.size();
    const int startIndex = safeModulo(m_target, tableSize);
    int index = startIndex;
    int probed = 0;

    QVector<bool> visited(tableSize, false);

    do {
        ++totalComparisons;
        QVector<QColor> highlights = baseHighlights();
        for (int i = 0; i < tableSize; ++i) {
            if (visited.at(i)) {
                highlights[i] = m_palette.visitedColor;
            }
        }
        highlights[index] = (probed == 0) ? m_palette.hashColor : m_palette.activeColor;

        Step step;
        step.highlights = highlights;
        step.comparisons = totalComparisons;
        step.description = QStringLiteral("哈希探测索引 %1，值为 %2").arg(index).arg(m_data.at(index));
        steps.append(step);

        if (m_data.at(index) == m_target) {
            highlights[index] = m_palette.foundColor;
            Step foundStep = step;
            foundStep.highlights = highlights;
            foundStep.description = QStringLiteral("哈希查找在索引 %1 找到目标值 %2").arg(index).arg(m_target);
            foundStep.foundIndex = index;
            steps.append(foundStep);
            foundIndex = index;
            break;
        }

        visited[index] = true;
        index = (index + 1) % tableSize;
        ++probed;
    } while (index != startIndex && probed <= tableSize);

    if (foundIndex == -1) {
        QVector<QColor> highlights = baseHighlights();
        for (int i = 0; i < tableSize; ++i) {
            if (visited.at(i)) {
                highlights[i] = m_palette.visitedColor;
            }
        }
        Step notFound;
        notFound.highlights = highlights;
        notFound.comparisons = totalComparisons;
        notFound.description = QStringLiteral("哈希查找未找到目标值 %1").arg(m_target);
        steps.append(notFound);
    }

    elapsedMs = timer.nsecsElapsed() / 1'000'000.0;
    return steps;
}

QVector<SearchAlgorithmVisualizer::Step> SearchAlgorithmVisualizer::buildBlockSteps(int &totalComparisons, int &foundIndex, double &elapsedMs) const
{
    QVector<Step> steps;
    totalComparisons = 0;
    foundIndex = -1;

    if (m_data.isEmpty()) {
        elapsedMs = 0.0;
        return steps;
    }

    if (!std::is_sorted(m_data.constBegin(), m_data.constEnd())) {
        Step step;
        step.highlights = baseHighlights();
        step.description = QStringLiteral("块查找需要有序数据，请先对数据排序");
        step.comparisons = 0;
        steps.append(step);
        elapsedMs = 0.0;
        return steps;
    }

    QElapsedTimer timer;
    timer.start();

    const int n = m_data.size();
    const int blockSize = std::max(1, static_cast<int>(std::sqrt(n)));
    QVector<int> blockEnds;
    for (int i = blockSize - 1; i < n; i += blockSize) {
        blockEnds.append(i);
    }
    if (blockEnds.isEmpty() || blockEnds.last() != n - 1) {
        blockEnds.append(n - 1);
    }

    int blockIndex = 0;
    QVector<bool> visited(n, false);

    while (blockIndex < blockEnds.size() && m_data.at(blockEnds.at(blockIndex)) < m_target) {
        int blockEnd = blockEnds.at(blockIndex);
        const int blockStart = blockIndex == 0 ? 0 : blockEnds.at(blockIndex - 1) + 1;

        QVector<QColor> highlights = baseHighlights();
        for (int i = 0; i < blockStart; ++i) {
            highlights[i] = m_palette.visitedColor;
        }
        for (int i = blockStart; i <= blockEnd; ++i) {
            highlights[i] = m_palette.blockColor;
            visited[i] = true;
        }

        ++totalComparisons;

        Step step;
        step.highlights = highlights;
        step.comparisons = totalComparisons;
        step.description = QStringLiteral("块查找跳过区间 [%1, %2]，最大值 %3 小于目标 %4")
            .arg(blockStart)
            .arg(blockEnd)
            .arg(m_data.at(blockEnd))
            .arg(m_target);
        steps.append(step);

        ++blockIndex;
    }

    if (blockIndex >= blockEnds.size()) {
        QVector<QColor> highlights = baseHighlights();
        for (int i = 0; i < n; ++i) {
            if (visited.at(i)) {
                highlights[i] = m_palette.visitedColor;
            }
        }
        Step notFound;
        notFound.highlights = highlights;
        notFound.comparisons = totalComparisons;
        notFound.description = QStringLiteral("块查找未找到目标值 %1").arg(m_target);
        steps.append(notFound);
        elapsedMs = timer.nsecsElapsed() / 1'000'000.0;
        return steps;
    }

    const int blockEnd = blockEnds.at(blockIndex);
    const int blockStart = blockIndex == 0 ? 0 : blockEnds.at(blockIndex - 1) + 1;

    QVector<QColor> highlights = baseHighlights();
    for (int i = 0; i < blockStart; ++i) {
        highlights[i] = m_palette.visitedColor;
    }
    for (int i = blockStart; i <= blockEnd; ++i) {
        highlights[i] = m_palette.rangeColor;
    }
    highlights[blockStart] = m_palette.lowColor;
    highlights[blockEnd] = m_palette.highColor;

    Step blockStep;
    blockStep.highlights = highlights;
    blockStep.comparisons = totalComparisons;
    blockStep.description = QStringLiteral("在线性检查块区间 [%1, %2]").arg(blockStart).arg(blockEnd);
    steps.append(blockStep);

    for (int i = blockStart; i <= blockEnd; ++i) {
        QVector<QColor> localHighlights = baseHighlights();
        for (int j = 0; j < blockStart; ++j) {
            localHighlights[j] = m_palette.visitedColor;
        }
        for (int j = blockStart; j <= blockEnd; ++j) {
            localHighlights[j] = m_palette.rangeColor;
        }
        localHighlights[i] = m_palette.activeColor;
        ++totalComparisons;

        Step step;
        step.highlights = localHighlights;
        step.comparisons = totalComparisons;
        step.description = QStringLiteral("块查找线性比较索引 %1 的值 %2").arg(i).arg(m_data.at(i));
        steps.append(step);

        if (m_data.at(i) == m_target) {
            localHighlights[i] = m_palette.foundColor;
            Step foundStep = step;
            foundStep.highlights = localHighlights;
            foundStep.description = QStringLiteral("块查找在索引 %1 找到目标值 %2").arg(i).arg(m_target);
            foundStep.foundIndex = i;
            steps.append(foundStep);
            foundIndex = i;
            break;
        }

        visited[i] = true;

        if (m_data.at(i) > m_target) {
            Step stopStep = step;
            stopStep.description = QStringLiteral("块查找在索引 %1 停止，值 %2 超过目标 %3").arg(i).arg(m_data.at(i)).arg(m_target);
            steps.append(stopStep);
            break;
        }
    }

    if (foundIndex == -1) {
        QVector<QColor> finalHighlights = baseHighlights();
        for (int i = 0; i < n; ++i) {
            if (visited.at(i)) {
                finalHighlights[i] = m_palette.visitedColor;
            }
        }
        Step notFound;
        notFound.highlights = finalHighlights;
        notFound.comparisons = totalComparisons;
        notFound.description = QStringLiteral("块查找未找到目标值 %1").arg(m_target);
        steps.append(notFound);
    }

    elapsedMs = timer.nsecsElapsed() / 1'000'000.0;
    return steps;
}

int SearchAlgorithmVisualizer::clampIndex(int index, int size)
{
    if (size <= 0) return 0;
    return std::max(0, std::min(index, size - 1));
}

int SearchAlgorithmVisualizer::safeModulo(int value, int modulo)
{
    if (modulo <= 0) {
        return 0;
    }

    int result = value % modulo;
    if (result < 0) {
        result += modulo;
    }
    return result;
}

void SearchAlgorithmVisualizer::resetRuntime()
{
    m_runtimeActive = false;
    m_runtimeStarted = false;
    m_accumulatedRuntimeNs = 0;
    m_runtimeTimer.invalidate();
    m_measuredTimeSeconds = 0.0;
}

void SearchAlgorithmVisualizer::startRuntimeIfNeeded()
{
    if (!m_runtimeStarted) {
        m_runtimeTimer.start();
        m_runtimeStarted = true;
        m_runtimeActive = true;
    } else if (!m_runtimeActive) {
        m_runtimeTimer.start();
        m_runtimeActive = true;
    }
}

void SearchAlgorithmVisualizer::pauseRuntime()
{
    if (m_runtimeActive) {
        m_accumulatedRuntimeNs += m_runtimeTimer.nsecsElapsed();
        m_runtimeActive = false;
    }
}

double SearchAlgorithmVisualizer::currentRuntimeSeconds() const
{
    qint64 totalNs = m_accumulatedRuntimeNs;
    if (m_runtimeActive) {
        totalNs += m_runtimeTimer.nsecsElapsed();
    }
    return static_cast<double>(totalNs) / 1'000'000'000.0;
}


