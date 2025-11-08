#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "datasetvisualizer.h"
#include "randomdatagenerator.h"

#include <algorithm>
#include <cmath>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QIntValidator>
#include <QFileDialog>
#include <QFile>
#include <QSaveFile>
#include <QMessageBox>
#include <QTextStream>
#include <QStringConverter>
#include <QFileInfo>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_centralWidget(nullptr)
    , m_mainLayout(nullptr)
    , m_mainSplitter(nullptr)
    , m_topToolbar(nullptr)
    , m_algorithmComboBox(nullptr)
    , m_dataInput(nullptr)
    , m_targetInput(nullptr)
    , m_generateButton(nullptr)
    , m_importButton(nullptr)
    , m_exportButton(nullptr)
    , m_arraySizeSpinBox(nullptr)
    , m_graphicsView(nullptr)
    , m_graphicsScene(nullptr)
    , m_controlPanel(nullptr)
    , m_playButton(nullptr)
    , m_pauseButton(nullptr)
    , m_stepButton(nullptr)
    , m_resetButton(nullptr)
    , m_speedSlider(nullptr)
    , m_speedLabel(nullptr)
    , m_statsGroup(nullptr)
    , m_comparisonsLabel(nullptr)
    , m_swapsLabel(nullptr)
    , m_timeLabel(nullptr)
    , m_progressBar(nullptr)
    , m_algorithmStatusLabel(nullptr)
    , m_hintLabel(nullptr)
    , m_toastLabel(nullptr)
    , m_toastTimer(nullptr)
    , m_buttonAnimation(nullptr)
    , m_animationTimer(nullptr)
    , m_datasetVisualizer(nullptr)
    , m_searchVisualizer(nullptr)
    , m_lastAlgorithm(SearchAlgorithmVisualizer::Algorithm::Linear)
    , m_lastTarget(0)
    , m_hasLastRun(false)
{
    ui->setupUi(this);
    setWindowIcon(QIcon(":/asset/ico.png"));
    m_datasetVisualizer = new DatasetVisualizer(this);
    m_searchVisualizer = new SearchAlgorithmVisualizer(m_datasetVisualizer, this);

    setupUI();
    applyGlassStyle();

    if (m_searchVisualizer) {
        connect(m_searchVisualizer, &SearchAlgorithmVisualizer::comparisonsChanged,
                this, [this](int comparisons) {
                    if (m_comparisonsLabel) {
                        m_comparisonsLabel->setText(QString::number(comparisons));
                    }
                });

        connect(m_searchVisualizer, &SearchAlgorithmVisualizer::progressChanged,
                this, &MainWindow::updateProgress);

        connect(m_searchVisualizer, &SearchAlgorithmVisualizer::descriptionChanged,
                this, [this](const QString &text) {
                    if (m_hintLabel) {
                        m_hintLabel->setText(text);
                    }
                });

        connect(m_searchVisualizer, &SearchAlgorithmVisualizer::finished,
                this, [this](bool found, int index) {
                    updatePlaybackButtons(false);
                    if (m_algorithmStatusLabel) {
                        if (found) {
                            m_algorithmStatusLabel->setText(QStringLiteral("✅ 找到目标值，索引 %1").arg(index));
                        } else {
                            m_algorithmStatusLabel->setText(QStringLiteral("❌ 未找到目标值"));
                        }
                    }
                });

        connect(m_searchVisualizer, &SearchAlgorithmVisualizer::playbackStateChanged,
                this, [this](bool playing) {
                    updatePlaybackButtons(playing);
                    if (playing && m_algorithmStatusLabel) {
                        m_algorithmStatusLabel->setText(QStringLiteral("算法执行中..."));
                    }
                });

        connect(m_searchVisualizer, &SearchAlgorithmVisualizer::timeMeasured,
                this, [this](double seconds) {
                    if (m_timeLabel) {
                        m_timeLabel->setText(QStringLiteral("%1 s").arg(QString::number(seconds, 'f', 2)));
                    }
                });
    }
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setupUI()
{
    // 设置窗口属性
    setWindowTitle("查找与搜索算法可视化工具 - SearchViz");
    setMinimumSize(1050, 700);
    resize(1050, 700);
    
    // 居中显示窗口
    QScreen *screen = QApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();
    int x = (screenGeometry.width() - width()) / 2;
    int y = (screenGeometry.height() - height()) / 2;
    move(x, y);
    
    // 创建中央部件和主布局
    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);
    
    m_mainLayout = new QVBoxLayout();
    m_mainLayout->setSpacing(12);
    m_mainLayout->setContentsMargins(15, 15, 15, 15);
    m_centralWidget->setLayout(m_mainLayout);
    
    // 设置各个区域
    setupTopToolbar();
    setupMainArea();
    setupStatusBar();
    setupToastWidget();
}

void MainWindow::setupTopToolbar()
{
    // 创建顶部工具栏
    m_topToolbar = addToolBar("主工具栏");
    m_topToolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_topToolbar->setMovable(false);
    m_topToolbar->setFloatable(false);
    m_topToolbar->setAllowedAreas(Qt::TopToolBarArea);
    m_topToolbar->setMinimumHeight(96);

    QWidget *toolbarContainer = new QWidget();
    toolbarContainer->setObjectName("toolbarContainer");
    toolbarContainer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    QGridLayout *toolbarLayout = new QGridLayout(toolbarContainer);
    toolbarLayout->setContentsMargins(10, 6, 10, 6);
    toolbarLayout->setHorizontalSpacing(14);
    toolbarLayout->setVerticalSpacing(8);
    toolbarLayout->setColumnStretch(0, 0);
    toolbarLayout->setColumnStretch(1, 0);
    toolbarLayout->setColumnStretch(2, 4);
    toolbarLayout->setColumnStretch(3, 1);
    toolbarLayout->setColumnStretch(4, 1);
    toolbarLayout->setColumnStretch(5, 2);

    // Logo标签
    QLabel *logoLabel = new QLabel("🔍 SearchViz");
    logoLabel->setObjectName("logoLabel");
    logoLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    logoLabel->setStyleSheet(
        "QLabel#logoLabel {"
        "    font-size: 22px;"
        "    font-weight: bold;"
        "    color: #2c3e50;"
        "    padding: 6px 14px;"
        "}"
    );

    toolbarLayout->addWidget(logoLabel, 0, 0, 2, 1, Qt::AlignVCenter);

    // 算法选择
    QLabel *algLabel = new QLabel("算法");
    algLabel->setStyleSheet("QLabel { font-weight: 600; }");
    toolbarLayout->addWidget(algLabel, 0, 1, Qt::AlignVCenter);

    m_algorithmComboBox = new QComboBox();
    m_algorithmComboBox->addItems({
        "线性查找 (Linear Search)",
        "二分查找 (Binary Search)",
        "插值查找 (Interpolation Search)",
        "斐波那契查找 (Fibonacci Search)",
        "跳跃查找 (Jump Search)",
        "指数查找 (Exponential Search)",
        "哈希查找 (Hash Search)",
        "块查找 (Block Search)"
    });
    m_algorithmComboBox->setMinimumWidth(160);
    m_algorithmComboBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolbarLayout->addWidget(m_algorithmComboBox, 0, 2);

    // 数据大小设置
    QLabel *sizeLabel = new QLabel("数据大小");
    sizeLabel->setStyleSheet("QLabel { font-weight: 600; }");
    toolbarLayout->addWidget(sizeLabel, 0, 3, Qt::AlignVCenter);

    m_arraySizeSpinBox = new QSpinBox();
    m_arraySizeSpinBox->setRange(10, 1000);
    m_arraySizeSpinBox->setValue(50);
    m_arraySizeSpinBox->setSuffix(" 个");
    m_arraySizeSpinBox->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    toolbarLayout->addWidget(m_arraySizeSpinBox, 0, 4);

    m_generateButton = new QPushButton("🎲 随机数据");
    m_generateButton->setMinimumHeight(36);
    m_generateButton->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Preferred);
    toolbarLayout->addWidget(m_generateButton, 1, 4);


    // 自定义数据输入
    QLabel *dataLabel = new QLabel("自定义数据");
    dataLabel->setStyleSheet("QLabel { font-weight: 600; }");
    toolbarLayout->addWidget(dataLabel, 1, 1, Qt::AlignVCenter);

    m_dataInput = new QLineEdit();
    m_dataInput->setPlaceholderText("输入数据，用逗号分隔 (如: 1,5,3,9,2)");
    m_dataInput->setMinimumWidth(220);
    m_dataInput->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolbarLayout->addWidget(m_dataInput, 1, 2, 1, 2);

    QLabel *targetLabel = new QLabel("查找目标");
    targetLabel->setStyleSheet("QLabel { font-weight: 600; }");
    toolbarLayout->addWidget(targetLabel, 2, 1, Qt::AlignVCenter);

    m_targetInput = new QLineEdit();
    m_targetInput->setPlaceholderText("输入目标值 (如: 42)");
    m_targetInput->setValidator(new QIntValidator(-1'000'000, 1'000'000, m_targetInput));
    m_targetInput->setMinimumWidth(140);
    m_targetInput->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Preferred);
    toolbarLayout->addWidget(m_targetInput, 2, 2, 1, 2);

    m_importButton = new QPushButton("📁 导入");
    m_importButton->setMinimumHeight(34);
    m_importButton->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Preferred);
    toolbarLayout->addWidget(m_importButton, 0, 5);
    // toolbarLayout->addWidget(m_importButton, 1, 4);

    m_exportButton = new QPushButton("💾 导出");
    m_exportButton->setMinimumHeight(34);
    m_exportButton->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Preferred);
    toolbarLayout->addWidget(m_exportButton, 1, 5);

    toolbarLayout->setRowStretch(0, 0);
    toolbarLayout->setRowStretch(1, 0);
    toolbarLayout->setRowStretch(2, 0);

    m_topToolbar->addWidget(toolbarContainer);

    // 连接信号槽
    connect(m_algorithmComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onAlgorithmChanged);
    connect(m_generateButton, &QPushButton::clicked, this, &MainWindow::onGenerateDataClicked);
    connect(m_importButton, &QPushButton::clicked, this, &MainWindow::onImportClicked);
    connect(m_exportButton, &QPushButton::clicked, this, &MainWindow::onExportClicked);
}

void MainWindow::setupMainArea()
{
    // 创建主分割器
    m_mainSplitter = new QSplitter(Qt::Horizontal, m_centralWidget);
    m_mainSplitter->setObjectName("mainSplitter");
    m_mainSplitter->setChildrenCollapsible(false);
    m_mainLayout->addWidget(m_mainSplitter, 1);
    
    // 创建可视化区域
    m_graphicsView = new QGraphicsView();
    m_graphicsView->setObjectName("visualizationView");
    m_graphicsScene = new QGraphicsScene();
    m_graphicsView->setScene(m_graphicsScene);
    m_graphicsView->setRenderHint(QPainter::Antialiasing, true);
    m_graphicsView->setDragMode(QGraphicsView::RubberBandDrag);
    m_graphicsView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    
    // 设置可视化区域样式
    m_graphicsView->setStyleSheet(
        "QGraphicsView#visualizationView {"
        "    border: 2px solid rgba(52, 152, 219, 0.3);"
        "    border-radius: 15px;"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(255, 255, 255, 0.95),"
        "        stop:1 rgba(245, 245, 255, 0.9));"
        "    selection-background-color: rgba(52, 152, 219, 0.3);"
        "}"
    );
    
    m_mainSplitter->addWidget(m_graphicsView);

    if (m_datasetVisualizer) {
        m_datasetVisualizer->setView(m_graphicsView);
        m_datasetVisualizer->setScene(m_graphicsScene);
    }
    
    // 创建右侧控制面板
    setupControlPanel();
    
    // 设置分割器比例 (可视化区域更大)
    m_mainSplitter->setStretchFactor(0, 5);
    m_mainSplitter->setStretchFactor(1, 2);
}

void MainWindow::setupControlPanel()
{
    // 创建控制面板框架
    m_controlPanel = new QFrame();
    m_controlPanel->setObjectName("controlPanel");
    m_controlPanel->setMinimumWidth(350);
    m_controlPanel->setMaximumWidth(350);
    m_controlPanel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    m_controlPanel->setFrameStyle(QFrame::NoFrame);
    
    // 控制面板布局
    QVBoxLayout *controlLayout = new QVBoxLayout(m_controlPanel);
    controlLayout->setSpacing(24);
    controlLayout->setContentsMargins(20, 20, 20, 20);

    const QString groupBoxStyle =
        "QGroupBox {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(255, 255, 255, 0.95),"
        "        stop:1 rgba(245, 245, 255, 0.9));"
        "    border: 2px solid rgba(52, 152, 219, 0.25);"
        "    border-radius: 18px;"
        "    margin-top: 12px;"
        "}"
        "QGroupBox::title {"
        "    subcontrol-origin: margin;"
        "    subcontrol-position: top left;"
        "    left: 18px;"
        "    padding: 0 8px;"
        "    color: #2c3e50;"
        "    font-weight: 600;"
        "}";
    
    // 播放控制组
    QGroupBox *playControlGroup = new QGroupBox("▶️ 播放控制");
    playControlGroup->setObjectName("playControlGroup");
    playControlGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    playControlGroup->setStyleSheet(groupBoxStyle);
    QGridLayout *playLayout = new QGridLayout(playControlGroup);
    playLayout->setSpacing(10);
    playLayout->setColumnStretch(0, 1);
    playLayout->setColumnStretch(1, 1);
    
    // 播放控制按钮
    m_playButton = new QPushButton("▶️ 播放");
    m_playButton->setObjectName("playButton");
    m_playButton->setMinimumHeight(45);
    
    m_pauseButton = new QPushButton("⏸️ 暂停");
    m_pauseButton->setObjectName("pauseButton");
    m_pauseButton->setMinimumHeight(45);
    m_pauseButton->setEnabled(false);
    
    m_stepButton = new QPushButton("⏭️ 单步");
    m_stepButton->setObjectName("stepButton");
    m_stepButton->setMinimumHeight(45);
    
    m_resetButton = new QPushButton("🔄 重置");
    m_resetButton->setObjectName("resetButton");
    m_resetButton->setMinimumHeight(45);
    
    playLayout->addWidget(m_playButton, 0, 0);
    playLayout->addWidget(m_pauseButton, 0, 1);
    playLayout->addWidget(m_stepButton, 1, 0);
    playLayout->addWidget(m_resetButton, 1, 1);
    
    playLayout->setContentsMargins(12, 20, 12, 12);

    controlLayout->addWidget(playControlGroup, 0, Qt::AlignTop);
    controlLayout->addSpacing(18);
    
    // 速度控制组
    QGroupBox *speedGroup = new QGroupBox("🚀 速度控制");
    speedGroup->setObjectName("speedGroup");
    speedGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    speedGroup->setStyleSheet(groupBoxStyle);
    QVBoxLayout *speedLayout = new QVBoxLayout(speedGroup);
    speedLayout->setSpacing(12);
    speedLayout->setContentsMargins(12, 20, 12, 16);
    
    m_speedLabel = new QLabel();
    m_speedLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_speedLabel->setStyleSheet("QLabel { font-weight: 500; color: #34495e; }");
    
    m_speedSlider = new QSlider(Qt::Horizontal);
    m_speedSlider->setRange(1, 10);
    m_speedSlider->setValue(5);
    m_speedSlider->setTickPosition(QSlider::TicksBelow);
    m_speedSlider->setTickInterval(1);
    m_speedSlider->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    
    QHBoxLayout *speedControlRow = new QHBoxLayout();
    speedControlRow->setSpacing(12);
    speedControlRow->addWidget(m_speedLabel);
    speedControlRow->addWidget(m_speedSlider, 1);
    
    speedLayout->addLayout(speedControlRow);
    
    m_speedLabel->setText(QString("速度 X%1").arg(m_speedSlider->value()));
    
    // 进度条
    m_progressBar = new QProgressBar();
    m_progressBar->setObjectName("progressBar");
    m_progressBar->setTextVisible(true);
    m_progressBar->setFormat("进度: %p%");
    m_progressBar->setMinimumHeight(25);
    m_progressBar->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    speedLayout->addWidget(m_progressBar);

    controlLayout->addWidget(speedGroup, 0, Qt::AlignTop);
    controlLayout->addSpacing(18);
    
    // 统计信息组
    m_statsGroup = new QGroupBox("📊 统计信息");
    m_statsGroup->setObjectName("statsGroup");
    m_statsGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    m_statsGroup->setStyleSheet(groupBoxStyle);
    QFormLayout *statsLayout = new QFormLayout(m_statsGroup);
    statsLayout->setSpacing(10);
    statsLayout->setContentsMargins(16, 20, 16, 16);
    
    m_comparisonsLabel = new QLabel("0");
    m_comparisonsLabel->setStyleSheet("QLabel { font-weight: bold; color: #e74c3c; }");
    
    m_swapsLabel = new QLabel("0 / 0");
    m_swapsLabel->setStyleSheet("QLabel { font-weight: bold; color: #3498db; }");
    
    m_timeLabel = new QLabel("0.00 s");
    m_timeLabel->setStyleSheet("QLabel { font-weight: bold; color: #27ae60; }");
    
    statsLayout->addRow("比较次数:", m_comparisonsLabel);
    statsLayout->addRow("步骤数:", m_swapsLabel);
    statsLayout->addRow("执行时间:", m_timeLabel);
    
    controlLayout->addWidget(m_statsGroup, 0, Qt::AlignTop);
    
    // 添加弹簧推到顶部
    controlLayout->addStretch();
    
    // 连接信号槽
    connect(m_playButton, &QPushButton::clicked, this, &MainWindow::onPlayClicked);
    connect(m_pauseButton, &QPushButton::clicked, this, &MainWindow::onPauseClicked);
    connect(m_stepButton, &QPushButton::clicked, this, &MainWindow::onStepClicked);
    connect(m_resetButton, &QPushButton::clicked, this, &MainWindow::onResetClicked);
    connect(m_speedSlider, &QSlider::valueChanged, this, &MainWindow::onSpeedChanged);
    
    // 将控制面板添加到主分割器
    m_mainSplitter->addWidget(m_controlPanel);
}

void MainWindow::setupStatusBar()
{
    // 创建状态栏组件
    m_algorithmStatusLabel = new QLabel("就绪 - 请选择算法开始可视化");
    m_algorithmStatusLabel->setStyleSheet(
        "QLabel {"
        "    padding: 5px 10px;"
        "    color: #2c3e50;"
        "    font-weight: 500;"
        "}"
    );
    
    m_hintLabel = new QLabel("💡 提示: 点击「生成随机数据」开始体验");
    m_hintLabel->setStyleSheet(
        "QLabel {"
        "    padding: 5px 10px;"
        "    color: #7f8c8d;"
        "    font-style: italic;"
        "}"
    );
    
    // 添加到状态栏
    statusBar()->addWidget(m_algorithmStatusLabel, 1);
    statusBar()->addPermanentWidget(m_hintLabel);
    
    // 状态栏样式
    statusBar()->setStyleSheet(
        "QStatusBar {"
        "    border-top: 1px solid rgba(52, 152, 219, 0.2);"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(255, 255, 255, 0.9),"
        "        stop:1 rgba(245, 245, 255, 0.8));"
        "    min-height: 30px;"
        "}"
    );
}

void MainWindow::applyGlassStyle()
{
    // 主窗口背景
    setStyleSheet(
        // 主窗口样式
        "QMainWindow {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,"
        "        stop:0 rgba(240, 248, 255, 0.95),"
        "        stop:0.5 rgba(230, 240, 255, 0.9),"
        "        stop:1 rgba(220, 235, 255, 0.85));"
        "}"
        
        // 工具栏样式
        "QToolBar {"
        "    border: none;"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(255, 255, 255, 0.95),"
        "        stop:1 rgba(245, 245, 255, 0.9));"
        "    border-bottom: 2px solid rgba(52, 152, 219, 0.2);"
        "    padding: 8px;"
        "    spacing: 8px;"
        "}"
        
        // 按钮通用样式
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(255, 255, 255, 0.9),"
        "        stop:1 rgba(240, 248, 255, 0.8));"
        "    border: 2px solid rgba(52, 152, 219, 0.3);"
        "    border-radius: 12px;"
        "    padding: 8px 16px;"
        "    font-weight: 500;"
        "    color: #2c3e50;"
        "    min-width: 80px;"
        "}"
        "QPushButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(52, 152, 219, 0.1),"
        "        stop:1 rgba(41, 128, 185, 0.15));"
        "    border-color: rgba(52, 152, 219, 0.5);"
        "    transform: translateY(-1px);"
        "}"
        "QPushButton:pressed {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(52, 152, 219, 0.2),"
        "        stop:1 rgba(41, 128, 185, 0.25));"
        "    transform: translateY(1px);"
        "}"
        "QPushButton:disabled {"
        "    background: rgba(189, 195, 199, 0.3);"
        "    color: rgba(127, 140, 141, 0.7);"
        "    border-color: rgba(189, 195, 199, 0.5);"
        "}"
        
        // 播放按钮特殊样式
        "QPushButton#playButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(46, 204, 113, 0.9),"
        "        stop:1 rgba(39, 174, 96, 0.8));"
        "    border-color: rgba(39, 174, 96, 0.5);"
        "    color: white;"
        "    font-weight: bold;"
        "}"
        "QPushButton#playButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(46, 204, 113, 1.0),"
        "        stop:1 rgba(39, 174, 96, 0.9));"
        "}"
        
        // 暂停按钮样式
        "QPushButton#pauseButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(241, 196, 15, 0.9),"
        "        stop:1 rgba(230, 126, 34, 0.8));"
        "    border-color: rgba(230, 126, 34, 0.5);"
        "    color: white;"
        "    font-weight: bold;"
        "}"
        
        // 重置按钮样式
        "QPushButton#resetButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(231, 76, 60, 0.9),"
        "        stop:1 rgba(192, 57, 43, 0.8));"
        "    border-color: rgba(192, 57, 43, 0.5);"
        "    color: white;"
        "    font-weight: bold;"
        "}"
        
        // 下拉框样式
        "QComboBox {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(255, 255, 255, 0.9),"
        "        stop:1 rgba(240, 248, 255, 0.8));"
        "    border: 2px solid rgba(52, 152, 219, 0.3);"
        "    border-radius: 8px;"
        "    padding: 6px 12px;"
        "    color: #2c3e50;"
        "    font-weight: 500;"
        "    min-height: 20px;"
        "}"
        "QComboBox:hover {"
        "    border-color: rgba(52, 152, 219, 0.5);"
        "}"
        "QComboBox::drop-down {"
        "    border: none;"
        "    width: 20px;"
        "}"
        "QComboBox::down-arrow {"
        "    image: none;"
        "    border-left: 5px solid transparent;"
        "    border-right: 5px solid transparent;"
        "    border-top: 5px solid rgba(52, 152, 219, 0.7);"
        "    margin-right: 5px;"
        "}"
        
        // 输入框样式
        "QLineEdit, QSpinBox {"
        "    background: rgba(255, 255, 255, 0.9);"
        "    border: 2px solid rgba(52, 152, 219, 0.3);"
        "    border-radius: 8px;"
        "    padding: 6px 12px;"
        "    color: #2c3e50;"
        "    font-weight: 500;"
        "}"
        "QLineEdit:focus, QSpinBox:focus {"
        "    border-color: rgba(52, 152, 219, 0.7);"
        "    background: rgba(255, 255, 255, 1.0);"
        "}"
        
        // 滑块样式
        "QSlider::groove:horizontal {"
        "    background: rgba(189, 195, 199, 0.5);"
        "    height: 6px;"
        "    border-radius: 3px;"
        "}"
        "QSlider::handle:horizontal {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(52, 152, 219, 0.9),"
        "        stop:1 rgba(41, 128, 185, 0.8));"
        "    border: 2px solid white;"
        "    width: 20px;"
        "    margin: -7px 0;"
        "    border-radius: 12px;"
        "}"
        "QSlider::handle:horizontal:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(52, 152, 219, 1.0),"
        "        stop:1 rgba(41, 128, 185, 0.9));"
        "}"
        
        // 进度条样式
        "QProgressBar {"
        "    background: rgba(236, 240, 241, 0.8);"
        "    border: 2px solid rgba(189, 195, 199, 0.5);"
        "    border-radius: 8px;"
        "    text-align: center;"
        "    font-weight: bold;"
        "    color: #2c3e50;"
        "}"
        "QProgressBar::chunk {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "        stop:0 rgba(52, 152, 219, 0.8),"
        "        stop:0.5 rgba(155, 89, 182, 0.8),"
        "        stop:1 rgba(142, 68, 173, 0.8));"
        "    border-radius: 6px;"
        "}"
        
        // 控制面板样式
        "QFrame#controlPanel {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "        stop:0 rgba(255, 255, 255, 0.95),"
        "        stop:1 rgba(245, 245, 255, 0.9));"
        "    border-left: 2px solid rgba(52, 152, 219, 0.2);"
        "    border-radius: 0px 15px 15px 0px;"
        "}"
        
        // 分割器样式
        "QSplitter#mainSplitter::handle {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
        "        stop:0 rgba(52, 152, 219, 0.3),"
        "        stop:0.5 rgba(255, 255, 255, 0.8),"
        "        stop:1 rgba(52, 152, 219, 0.3));"
        "    width: 3px;"
        "}"
        "QSplitter#mainSplitter::handle:hover {"
        "    background: rgba(52, 152, 219, 0.5);"
        "}"
    );
    
    // 为按钮添加阴影效果
    createHoverAnimation(m_playButton);
    createHoverAnimation(m_pauseButton);
    createHoverAnimation(m_stepButton);
    createHoverAnimation(m_resetButton);
    createHoverAnimation(m_generateButton);
    createHoverAnimation(m_importButton);
    createHoverAnimation(m_exportButton);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    updateToastPosition();

    if (m_datasetVisualizer && !m_currentData.isEmpty()) {
        m_datasetVisualizer->refresh(false);
    }
}

void MainWindow::visualizeDataset(const QVector<int>& data)
{
    if (m_datasetVisualizer) {
        m_datasetVisualizer->visualize(data);
    }
}

void MainWindow::resetControlsForNewDataset()
{
    if (m_playButton) m_playButton->setEnabled(true);
    if (m_pauseButton) m_pauseButton->setEnabled(false);
    if (m_stepButton) m_stepButton->setEnabled(true);
    if (m_resetButton) m_resetButton->setEnabled(true);

    if (m_comparisonsLabel) m_comparisonsLabel->setText("0");
    if (m_swapsLabel) m_swapsLabel->setText("0 / 0");
    if (m_timeLabel) m_timeLabel->setText("0.00 s");
    if (m_progressBar) {
        m_progressBar->setValue(0);
        m_progressBar->setFormat("进度: %p%");
    }
    m_hasLastRun = false;
}

void MainWindow::populateDataInput(const QVector<int>& data)
{
    if (!m_dataInput) return;

    QString text;
    text.reserve(data.size() * 4);

    for (int i = 0; i < data.size(); ++i) {
        if (i > 0) {
            text.append(',');
        }
        text.append(QString::number(data.at(i)));
    }

    m_dataInput->setText(text);
    m_dataInput->setCursorPosition(0);
}

void MainWindow::setupToastWidget()
{
    if (!m_centralWidget || m_toastLabel) {
        if (!m_toastTimer && m_toastLabel) {
            m_toastTimer = new QTimer(this);
            m_toastTimer->setSingleShot(true);
            connect(m_toastTimer, &QTimer::timeout, this, [this]() {
                if (m_toastLabel) {
                    m_toastLabel->hide();
                }
            });
        }
        return;
    }

    m_toastLabel = new QLabel(m_centralWidget);
    m_toastLabel->setObjectName("toastLabel");
    m_toastLabel->setAlignment(Qt::AlignCenter);
    m_toastLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_toastLabel->setStyleSheet(
        "QLabel#toastLabel {"
        "    background: rgba(44, 62, 80, 0.86);"
        "    color: white;"
        "    border-radius: 14px;"
        "    padding: 10px 18px;"
        "    font-weight: 500;"
        "    font-size: 13px;"
        "    letter-spacing: 0.5px;"
        "}"
    );
    m_toastLabel->hide();
    m_toastLabel->raise();

    if (!m_toastTimer) {
        m_toastTimer = new QTimer(this);
        m_toastTimer->setSingleShot(true);
        connect(m_toastTimer, &QTimer::timeout, this, [this]() {
            if (m_toastLabel) {
                m_toastLabel->hide();
            }
        });
    }
}

void MainWindow::showToast(const QString &message, int durationMs)
{
    if (!m_toastLabel) {
        setupToastWidget();
    }

    if (!m_toastLabel) {
        return;
    }

    m_toastLabel->setText(message);
    m_toastLabel->adjustSize();
    updateToastPosition();
    m_toastLabel->show();
    m_toastLabel->raise();

    if (m_toastTimer) {
        m_toastTimer->stop();
        m_toastTimer->start(durationMs);
    }
}

void MainWindow::updateToastPosition()
{
    if (!m_toastLabel || !m_centralWidget) {
        return;
    }

    const QSize toastSize = m_toastLabel->sizeHint();
    const int x = (m_centralWidget->width() - toastSize.width()) / 2;
    const int y = std::max(24, static_cast<int>(m_centralWidget->height() * 0.08));
    m_toastLabel->move(x, y);
}

QVector<int> MainWindow::parseDataString(const QString &text, bool *ok) const
{
    if (ok) {
        *ok = false;
    }

    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) {
        if (ok) {
            *ok = true;
        }
        return {};
    }

    const QStringList parts = trimmed.split(QRegularExpression(R"([\s,，;；]+)"),
                                            Qt::SkipEmptyParts);
    if (parts.isEmpty()) {
        return {};
    }

    QVector<int> result;
    result.reserve(parts.size());

    for (const QString &part : parts) {
        bool valueOk = false;
        const int value = part.trimmed().toInt(&valueOk);
        if (!valueOk) {
            if (ok) {
                *ok = false;
            }
            return {};
        }
        result.append(value);
    }

    if (ok) {
        *ok = true;
    }

    return result;
}

QVector<int> MainWindow::parseInputData(bool *ok) const
{
    if (!m_dataInput) {
        if (ok) {
            *ok = false;
        }
        return {};
    }

    return parseDataString(m_dataInput->text(), ok);
}

bool MainWindow::algorithmRequiresSortedData(SearchAlgorithmVisualizer::Algorithm algorithm) const
{
    switch (algorithm) {
    case SearchAlgorithmVisualizer::Algorithm::Binary:
    case SearchAlgorithmVisualizer::Algorithm::Interpolation:
    case SearchAlgorithmVisualizer::Algorithm::Fibonacci:
    case SearchAlgorithmVisualizer::Algorithm::Jump:
    case SearchAlgorithmVisualizer::Algorithm::Exponential:
    case SearchAlgorithmVisualizer::Algorithm::Block:
        return true;
    default:
        return false;
    }
}

bool MainWindow::ensureSortedForAlgorithm(SearchAlgorithmVisualizer::Algorithm algorithm, bool displayToast)
{
    if (!algorithmRequiresSortedData(algorithm) || m_currentData.isEmpty()) {
        return false;
    }

    const bool alreadySorted = std::is_sorted(m_currentData.cbegin(), m_currentData.cend());

    if (!alreadySorted) {
        QVector<int> sorted = m_currentData;
        std::sort(sorted.begin(), sorted.end());
        m_currentData = sorted;
        populateDataInput(m_currentData);
        visualizeDataset(m_currentData);
        resetControlsForNewDataset();
    }

    if (displayToast) {
        if (alreadySorted) {
            showToast(QStringLiteral("该算法需要有序数据，当前数据已满足要求"));
        } else {
            showToast(QStringLiteral("该算法需要有序数据，已自动为您完成排序"));
        }
    }

    return !alreadySorted;
}

bool MainWindow::ensureDatasetFromInput()
{
    bool parseOk = false;
    QVector<int> parsed = parseInputData(&parseOk);

    if (parseOk && !parsed.isEmpty()) {
        const bool dataChanged = (parsed != m_currentData);
        if (dataChanged) {
            m_currentData = parsed;
            visualizeDataset(m_currentData);
            resetControlsForNewDataset();
            if (m_searchVisualizer) {
                m_searchVisualizer->setDataset(m_currentData);
            }
        } else if (m_searchVisualizer && !m_searchVisualizer->hasStepsPrepared()) {
            m_searchVisualizer->setDataset(m_currentData);
        }
        return true;
    }

    if (!parseOk && m_dataInput && !m_dataInput->text().trimmed().isEmpty()) {
        if (m_algorithmStatusLabel) {
            m_algorithmStatusLabel->setText("输入数据格式有误，请检查");
        }
        if (m_hintLabel) {
            m_hintLabel->setText("示例: 1, 3, 5, 7 或使用逗号/空格分隔的整数");
        }
        return false;
    }

    if (!m_currentData.isEmpty()) {
        if (m_searchVisualizer) {
            m_searchVisualizer->setDataset(m_currentData);
        }
        return true;
    }

    if (m_algorithmStatusLabel) {
        m_algorithmStatusLabel->setText("未检测到数据，请先生成或输入数据");
    }
    if (m_hintLabel) {
        m_hintLabel->setText("点击「随机数据」或在输入框中输入数据");
    }
    return false;
}

SearchAlgorithmVisualizer::Algorithm MainWindow::currentSearchAlgorithm() const
{
    if (!m_algorithmComboBox) {
        return SearchAlgorithmVisualizer::Algorithm::Linear;
    }

    int index = m_algorithmComboBox->currentIndex();
    const int maxIndex = static_cast<int>(SearchAlgorithmVisualizer::Algorithm::Block);
    index = std::clamp(index, 0, maxIndex);
    return static_cast<SearchAlgorithmVisualizer::Algorithm>(index);
}

void MainWindow::updateProgress(int currentStep, int totalSteps)
{
    int percentage = 0;
    if (totalSteps > 0) {
        percentage = static_cast<int>(std::round((currentStep * 100.0) / totalSteps));
    }

    if (m_progressBar) {
        m_progressBar->setValue(std::clamp(percentage, 0, 100));
        if (totalSteps > 0) {
            m_progressBar->setFormat(QStringLiteral("进度: %p% (%1/%2)")
                .arg(currentStep)
                .arg(totalSteps));
        } else {
            m_progressBar->setFormat("进度: %p%");
        }
    }

    if (m_swapsLabel) {
        m_swapsLabel->setText(QStringLiteral("%1 / %2").arg(currentStep).arg(totalSteps));
    }
}

void MainWindow::updatePlaybackButtons(bool isPlaying)
{
    if (m_playButton) {
        m_playButton->setEnabled(!isPlaying);
    }
    if (m_pauseButton) {
        m_pauseButton->setEnabled(isPlaying);
    }
    if (m_stepButton) {
        m_stepButton->setEnabled(!isPlaying);
    }
}

void MainWindow::createHoverAnimation(QWidget* widget)
{
    if (!widget) return;
    
    // 创建阴影效果
    QGraphicsDropShadowEffect* shadowEffect = new QGraphicsDropShadowEffect(widget);
    shadowEffect->setBlurRadius(15);
    shadowEffect->setColor(QColor(52, 152, 219, 100));
    shadowEffect->setOffset(0, 3);
    widget->setGraphicsEffect(shadowEffect);
}

// 槽函数实现
void MainWindow::onAlgorithmChanged()
{
    if (!m_algorithmComboBox) return;
    
    QString algorithm = m_algorithmComboBox->currentText();
    m_algorithmStatusLabel->setText(QString("已选择算法: %1").arg(algorithm));
    
    // 更新提示信息
    if (algorithm.contains("二分查找") ||
        algorithm.contains("插值查找") ||
        algorithm.contains("斐波那契查找") ||
        algorithm.contains("跳跃查找") ||
        algorithm.contains("指数查找") ||
        algorithm.contains("块查找")) {
        m_hintLabel->setText("💡 提示: 该算法需要有序数据，建议生成或输入有序数据");
    } else if (algorithm.contains("哈希")) {
        m_hintLabel->setText("💡 提示: 哈希查找具有O(1)平均时间复杂度");
    } else {
        m_hintLabel->setText("💡 提示: 点击播放开始算法演示");
    }
}

void MainWindow::onPlayClicked()
{
    if (!ensureDatasetFromInput()) {
        return;
    }

    if (!m_searchVisualizer) {
        return;
    }

    if (m_currentData.isEmpty()) {
        if (m_algorithmStatusLabel) {
            m_algorithmStatusLabel->setText("当前没有数据，无法执行查找");
        }
        if (m_hintLabel) {
            m_hintLabel->setText("请先生成或输入一组数据");
        }
        return;
    }

    QString targetText = m_targetInput ? m_targetInput->text().trimmed() : QString();
    bool autoSelectedTarget = false;
    int targetValue = 0;
    bool targetOk = false;

    if (targetText.isEmpty()) {
        const int randomIndex = QRandomGenerator::global()->bounded(m_currentData.size());
        targetValue = m_currentData.at(randomIndex);
        targetOk = true;
        autoSelectedTarget = true;
        if (m_targetInput) {
            m_targetInput->setText(QString::number(targetValue));
        }
    } else {
        targetValue = targetText.toInt(&targetOk);
    }

    if (!targetOk) {
        if (m_algorithmStatusLabel) {
            m_algorithmStatusLabel->setText("目标值格式不正确");
        }
        if (m_hintLabel) {
            m_hintLabel->setText("请输入整数作为目标值");
        }
        if (m_targetInput) {
            m_targetInput->setFocus();
        }
        return;
    }

    const auto algorithm = currentSearchAlgorithm();
    const int speedValue = m_speedSlider ? m_speedSlider->value() : 5;

    const bool hasPrepared = m_searchVisualizer->hasStepsPrepared();
    const bool finished = m_searchVisualizer->isFinished();
    const bool sameSetup = m_hasLastRun && hasPrepared && !finished &&
        m_lastAlgorithm == algorithm && m_lastTarget == targetValue;

    bool needsPreparation = !sameSetup;
    if (autoSelectedTarget) {
        needsPreparation = true;
    }
    bool sortedChanged = ensureSortedForAlgorithm(algorithm, needsPreparation);

    if (sortedChanged) {
        needsPreparation = true;
    }

    if (needsPreparation) {
        m_searchVisualizer->setDataset(m_currentData);
        m_searchVisualizer->setAlgorithm(algorithm);
        m_searchVisualizer->setTarget(targetValue);

        if (m_comparisonsLabel) m_comparisonsLabel->setText("0");
        if (m_swapsLabel) m_swapsLabel->setText("0 / 0");
    if (m_timeLabel) m_timeLabel->setText("0.00 s");
        if (m_progressBar) {
            m_progressBar->setValue(0);
            m_progressBar->setFormat("进度: %p%");
        }

        m_hasLastRun = true;
        m_lastAlgorithm = algorithm;
        m_lastTarget = targetValue;
    }

    m_searchVisualizer->setPlaybackSpeed(speedValue);

    if (m_algorithmStatusLabel) {
        if (needsPreparation) {
            m_algorithmStatusLabel->setText(QString("正在执行 %1 ...").arg(
                m_algorithmComboBox ? m_algorithmComboBox->currentText() : QStringLiteral("算法")));
        } else {
            m_algorithmStatusLabel->setText("算法继续运行中...");
        }
    }

    if (m_hintLabel) {
        if (needsPreparation) {
            if (autoSelectedTarget) {
                m_hintLabel->setText(QStringLiteral("⚡ 算法正在运行中 (已自动选择目标值 %1)").arg(targetValue));
            } else {
                m_hintLabel->setText("⚡ 算法正在运行中");
            }
        } else {
            m_hintLabel->setText("▶️ 算法已恢复执行");
        }
    }

    m_searchVisualizer->play();
}

void MainWindow::onPauseClicked()
{
    if (m_searchVisualizer) {
        m_searchVisualizer->pause();
    }

    updatePlaybackButtons(false);

    if (m_algorithmStatusLabel) {
        m_algorithmStatusLabel->setText("算法已暂停");
    }
    if (m_hintLabel) {
        m_hintLabel->setText("⏸️ 可以继续播放或单步执行");
    }
}

void MainWindow::onStepClicked()
{
    if (!m_searchVisualizer) {
        return;
    }

    if (!ensureDatasetFromInput()) {
        return;
    }

    if (m_currentData.isEmpty()) {
        if (m_algorithmStatusLabel) {
            m_algorithmStatusLabel->setText("当前没有数据，无法执行查找");
        }
        if (m_hintLabel) {
            m_hintLabel->setText("请先生成或输入一组数据");
        }
        return;
    }

    bool preparingNewRun = !m_searchVisualizer->hasStepsPrepared();

    QString targetText = m_targetInput ? m_targetInput->text().trimmed() : QString();
    bool autoSelectedTarget = false;
    int targetValue = 0;
    bool targetOk = false;

    if (targetText.isEmpty()) {
        const int randomIndex = QRandomGenerator::global()->bounded(m_currentData.size());
        targetValue = m_currentData.at(randomIndex);
        targetOk = true;
        autoSelectedTarget = true;
        if (m_targetInput) {
            m_targetInput->setText(QString::number(targetValue));
        }
    } else {
        targetValue = targetText.toInt(&targetOk);
    }

    if (!targetOk) {
        if (m_algorithmStatusLabel) {
            m_algorithmStatusLabel->setText("目标值格式不正确");
        }
        if (m_hintLabel) {
            m_hintLabel->setText("请输入整数作为目标值");
        }
        if (m_targetInput) {
            m_targetInput->setFocus();
        }
        return;
    }

    const auto algorithm = currentSearchAlgorithm();
    const int speedValue = m_speedSlider ? m_speedSlider->value() : 5;

    const bool hasPrepared = m_searchVisualizer->hasStepsPrepared();
    const bool finished = m_searchVisualizer->isFinished();
    const bool sameSetup = m_hasLastRun && hasPrepared && !finished &&
        m_lastAlgorithm == algorithm && m_lastTarget == targetValue;

    preparingNewRun = preparingNewRun || !sameSetup;
    if (autoSelectedTarget) {
        preparingNewRun = true;
    }

    bool sortedChanged = ensureSortedForAlgorithm(algorithm, preparingNewRun);
    if (sortedChanged) {
        preparingNewRun = true;
    }

    m_searchVisualizer->pause();

    if (preparingNewRun) {
        m_searchVisualizer->setDataset(m_currentData);
        m_searchVisualizer->setAlgorithm(algorithm);
        m_searchVisualizer->setTarget(targetValue);

        if (m_comparisonsLabel) m_comparisonsLabel->setText("0");
        if (m_swapsLabel) m_swapsLabel->setText("0 / 0");
        if (m_timeLabel) m_timeLabel->setText("0.00 s");
        if (m_progressBar) {
            m_progressBar->setValue(0);
            m_progressBar->setFormat("进度: %p%");
        }

        m_hasLastRun = true;
        m_lastAlgorithm = algorithm;
        m_lastTarget = targetValue;
    }

    m_searchVisualizer->setPlaybackSpeed(speedValue);

    if (m_algorithmStatusLabel) {
        m_algorithmStatusLabel->setText("单步执行中...");
    }
    if (m_hintLabel) {
        if (preparingNewRun && autoSelectedTarget) {
            m_hintLabel->setText(QStringLiteral("👆 单步执行 (自动目标值 %1)").arg(targetValue));
        } else {
            m_hintLabel->setText("👆 点击继续下一步");
        }
    }

    m_searchVisualizer->step();
    updatePlaybackButtons(false);
}

void MainWindow::onResetClicked()
{
    if (m_searchVisualizer) {
        m_searchVisualizer->reset();
    }

    resetControlsForNewDataset();
    updatePlaybackButtons(false);

    if (m_algorithmStatusLabel) {
        m_algorithmStatusLabel->setText("已重置 - 准备开始新的演示");
    }
    if (m_hintLabel) {
        m_hintLabel->setText("🔄 系统已重置，可以开始新的算法演示");
    }
}

void MainWindow::onSpeedChanged(int value)
{
    if (m_speedLabel) {
        m_speedLabel->setText(QString("速度 X%1").arg(value));
    }
    
    m_hintLabel->setText(QString("⚡ 动画速度倍率: X%1").arg(value));

    if (m_searchVisualizer) {
        m_searchVisualizer->setPlaybackSpeed(value);
    }
}

void MainWindow::onGenerateDataClicked()
{
    if (!m_arraySizeSpinBox) return;
    
    int size = m_arraySizeSpinBox->value();
    if (size <= 0) return;

    QVector<int> generated = RandomDataGenerator::generate(size, 10, 999);

    if (generated.isEmpty()) {
        return;
    }

    m_currentData = generated;

    populateDataInput(m_currentData);
    resetControlsForNewDataset();
    visualizeDataset(m_currentData);
    if (m_searchVisualizer) {
        m_searchVisualizer->setDataset(m_currentData);
    }
    if (m_targetInput && !m_currentData.isEmpty() && m_targetInput->text().trimmed().isEmpty()) {
        const int randomIndex = QRandomGenerator::global()->bounded(m_currentData.size());
        m_targetInput->setText(QString::number(m_currentData.at(randomIndex)));
    }

    if (m_algorithmStatusLabel) {
        m_algorithmStatusLabel->setText(QString("已生成 %1 个随机数据").arg(size));
    }

    if (m_hintLabel) {
        m_hintLabel->setText("🎯 点击播放或单步按钮以开始演示");
    }
}

void MainWindow::onImportClicked()
{
    QString filter = QStringLiteral("CSV 文件 (*.csv);;文本文件 (*.txt);;所有文件 (*.*)");
    QString filePath = QFileDialog::getOpenFileName(this, QStringLiteral("导入数据"), QString(), filter);
    if (filePath.isEmpty()) {
        return;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("导入失败"),
                             QStringLiteral("无法打开文件:\n%1").arg(file.errorString()));
        return;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    const QString content = in.readAll();
    file.close();

    bool parseOk = false;
    QVector<int> importedData = parseDataString(content, &parseOk);
    if (!parseOk || importedData.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("导入失败"),
                             QStringLiteral("文件中未找到有效的整数数据，请确认格式是否正确。"));
        return;
    }

    m_currentData = importedData;
    populateDataInput(m_currentData);
    resetControlsForNewDataset();
    visualizeDataset(m_currentData);
    if (m_searchVisualizer) {
        m_searchVisualizer->setDataset(m_currentData);
    }
    if (m_arraySizeSpinBox) {
        m_arraySizeSpinBox->setValue(m_currentData.size());
    }
    if (m_targetInput) {
        m_targetInput->clear();
    }

    QFileInfo info(filePath);
    if (m_algorithmStatusLabel) {
        m_algorithmStatusLabel->setText(QStringLiteral("已导入 %1 个数据（来源: %2）")
                                        .arg(m_currentData.size())
                                        .arg(info.fileName()));
    }
    if (m_hintLabel) {
        m_hintLabel->setText(QStringLiteral("🎯 数据已准备好，选择算法后即可播放或单步执行"));
    }
    showToast(QStringLiteral("导入成功: %1").arg(info.fileName()));
}

void MainWindow::onExportClicked()
{
    if (!ensureDatasetFromInput() || m_currentData.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("导出数据"),
                                 QStringLiteral("当前没有可导出的数据，请先生成或导入数据。"));
        return;
    }

    QString selectedFilter;
    QString filePath = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("导出数据"),
        QString(),
        QStringLiteral("CSV 文件 (*.csv);;文本文件 (*.txt);;所有文件 (*.*)"),
        &selectedFilter);

    if (filePath.isEmpty()) {
        return;
    }

    if (!filePath.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive) &&
        !filePath.endsWith(QStringLiteral(".txt"), Qt::CaseInsensitive)) {
        if (selectedFilter.contains(QStringLiteral("csv"), Qt::CaseInsensitive)) {
            filePath.append(QStringLiteral(".csv"));
        } else if (selectedFilter.contains(QStringLiteral("txt"), Qt::CaseInsensitive)) {
            filePath.append(QStringLiteral(".txt"));
        } else {
            filePath.append(QStringLiteral(".txt"));
        }
    }

    const bool isCsv = filePath.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive);
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, QStringLiteral("导出失败"),
                             QStringLiteral("无法写入文件:\n%1").arg(file.errorString()));
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);

    QStringList parts;
    parts.reserve(m_currentData.size());
    for (int value : m_currentData) {
        parts << QString::number(value);
    }

    if (isCsv) {
        out << parts.join(QStringLiteral(","));
    } else {
        out << parts.join(QStringLiteral(" "));
    }
    if (!parts.isEmpty()) {
        out << '\n';
    }

    if (!file.commit()) {
        QMessageBox::warning(this, QStringLiteral("导出失败"),
                             QStringLiteral("写入文件时出现问题:\n%1").arg(file.errorString()));
        return;
    }

    QFileInfo info(filePath);
    if (m_algorithmStatusLabel) {
        m_algorithmStatusLabel->setText(QStringLiteral("已导出 %1 个数据到 %2")
                                        .arg(m_currentData.size())
                                        .arg(info.fileName()));
    }
    if (m_hintLabel) {
        m_hintLabel->setText(QStringLiteral("💾 导出成功，可在目标文件中查看数据"));
    }
    showToast(QStringLiteral("导出成功: %1").arg(info.fileName()));
}
