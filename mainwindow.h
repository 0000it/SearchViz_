#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QComboBox>
#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QLineEdit>
#include <QGroupBox>
#include <QProgressBar>
#include <QStatusBar>
#include <QToolBar>
#include <QSplitter>
#include <QTextEdit>
#include <QSpinBox>
#include <QFrame>
#include <QSizePolicy>
#include <QGraphicsEffect>
#include <QGraphicsDropShadowEffect>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QTimer>
#include <QBrush>
#include <QPen>
#include <QLinearGradient>
#include <QFont>
#include <QColor>
#include <QPainter>
#include <QScreen>
#include <QApplication>
#include <QResizeEvent>
#include <QVector>

#include "searchalgorithmvisualizer.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class DatasetVisualizer;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onAlgorithmChanged();
    void onPlayClicked();
    void onPauseClicked();
    void onStepClicked();
    void onResetClicked();
    void onSpeedChanged(int value);
    void onGenerateDataClicked();
    void onImportClicked();
    void onExportClicked();

private:
    void setupUI();
    void setupTopToolbar();
    void setupMainArea();
    void setupControlPanel();
    void setupStatusBar();
    void applyGlassStyle();
    void createHoverAnimation(QWidget* widget);
    void visualizeDataset(const QVector<int>& data);
    void resetControlsForNewDataset();
    void populateDataInput(const QVector<int>& data);
    QVector<int> parseInputData(bool *ok = nullptr) const;
    QVector<int> parseDataString(const QString &text, bool *ok = nullptr) const;
    void setupToastWidget();
    void showToast(const QString &message, int durationMs = 2600);
    void updateToastPosition();
    void updateProgress(int currentStep, int totalSteps);
    void updatePlaybackButtons(bool isPlaying);
    SearchAlgorithmVisualizer::Algorithm currentSearchAlgorithm() const;
    bool ensureDatasetFromInput();
    bool algorithmRequiresSortedData(SearchAlgorithmVisualizer::Algorithm algorithm) const;
    bool ensureSortedForAlgorithm(SearchAlgorithmVisualizer::Algorithm algorithm, bool displayToast);
    
    Ui::MainWindow *ui;
    
    // 主要组件
    QWidget *m_centralWidget;
    QVBoxLayout *m_mainLayout;
    QSplitter *m_mainSplitter;
    
    // 顶部工具栏组件
    QToolBar *m_topToolbar;
    QComboBox *m_algorithmComboBox;
    QLineEdit *m_dataInput;
    QLineEdit *m_targetInput;
    QPushButton *m_generateButton;
    QPushButton *m_importButton;
    QPushButton *m_exportButton;
    QSpinBox *m_arraySizeSpinBox;
    
    // 可视化区域
    QGraphicsView *m_graphicsView;
    QGraphicsScene *m_graphicsScene;
    
    // 右侧控制面板
    QFrame *m_controlPanel;
    QPushButton *m_playButton;
    QPushButton *m_pauseButton;
    QPushButton *m_stepButton;
    QPushButton *m_resetButton;
    QSlider *m_speedSlider;
    QLabel *m_speedLabel;
    
    // 统计信息组件
    QGroupBox *m_statsGroup;
    QLabel *m_comparisonsLabel;
    QLabel *m_swapsLabel;
    QLabel *m_timeLabel;
    QProgressBar *m_progressBar;
    
    // 状态栏
    QLabel *m_algorithmStatusLabel;
    QLabel *m_hintLabel;
    
    // Toast 提示
    QLabel *m_toastLabel;
    QTimer *m_toastTimer;
    
    // 动画相关
    QPropertyAnimation *m_buttonAnimation;
    QTimer *m_animationTimer;

    // 数据与可视化
    DatasetVisualizer *m_datasetVisualizer;
    SearchAlgorithmVisualizer *m_searchVisualizer;
    QVector<int> m_currentData;
    SearchAlgorithmVisualizer::Algorithm m_lastAlgorithm;
    int m_lastTarget;
    bool m_hasLastRun;
};
#endif // MAINWINDOW_H
