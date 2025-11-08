# 🔍 SearchViz – 查找算法可视化工具  
🎉 *Let algorithms dance before your eyes!* | *让查找算法跃然眼前！*

---

## 🎈 Introduction | 项目简介

> **SearchViz** is a Qt-based desktop playground for visual learners.  
> **SearchViz** 是一款基于 Qt 的桌面端算法可视化工具，为视觉化学习量身打造。

✨ Whether you’re a student revising data structures or a teacher explaining algorithm intuition, SearchViz brings every search step to life with smooth animation, playful UI, and intuitive stats.

✨ 无论是复习数据结构的你，还是授课讲解算法的老师，SearchViz 都能用流畅动画、轻盈界面与即时统计，让每一次查找跃然屏幕。

---

## 🌟 Signature Highlights | 亮点速览

| Icon | Feature (EN) | 功能亮点 (中文) |
|:---:|:---|:---|
| 🖥️ | Frosted glass UI | 玻璃拟态的清爽界面 |
| ⚙️ | 8 classic search algorithms | 8 种经典查找算法全面覆盖 |
| 🎬 | Play / pause / step controls | 播放、暂停、单步一步到位 |
| 📊 | Live stats (comparisons, progress, time) | 实时统计比较次数、进度、执行秒数 |
| 📂 | Import/export TXT & CSV | TXT / CSV 一键导入导出 |
| 🧠 | Auto-sort suggestion | 有序算法自动排序并提示 |
| 🧊 | Toast + status hints | 状态栏 + Toast 温柔提醒 |
| 🎨 | Colorful column animations | 色彩柱状条视觉化每一步 |

---

## 🎬 Live Demo | 演示动图

<p align="center">
  <img src="asset/show.gif" width="75%" alt="Dataset Controls Preview"/>
  <br/>
  <em>Dataset creation, import & control panel · 数据生成、导入与控制面板</em>
</p>

<p align="center">
  <img src="asset/show1.gif" width="75%" alt="Algorithms in Action"/>
  <br/>
  <em>Search algorithms in motion · 查找算法动态可视化</em>
</p>

---

## 📚 Feature Breakdown | 功能解构

### 🔢 Data Studio | 数据工作台
- 🎲 Generate random datasets with a single click  
  一键生成指定规模的随机数据
- ✍️ Parse custom input (comma / space / newline separated)  
  支持逗号、空格、换行等格式的自定义输入
- 📂 Import from TXT / CSV (UTF-8 auto-recognized)  
  自动解析 UTF-8 TXT／CSV 文件
- 💾 Export current dataset to TXT / CSV  
  将当前数据集导出为 TXT / CSV

### 🧭 Algorithm Gallery | 算法画廊
| Category | 中文 | English | Icon |
| --- | --- | --- | --- |
| 基础 | 线性查找 | Linear Search | 🔍 |
| 有序 | 二分查找 | Binary Search | ⚡ |
| 有序 | 插值查找 | Interpolation Search | 🎯 |
| 有序 | 斐波那契查找 | Fibonacci Search | 🌀 |
| 有序 | 跳跃查找 | Jump Search | 🦘 |
| 有序 | 指数查找 | Exponential Search | 🚀 |
| 哈希 | 哈希查找 | Hash Search | 🧮 |
| 有序 | 块查找 | Block Search | 📦 |

> 💡 Algorithms requiring sorted data trigger an auto-sort with a floating toast.  
> 💡 凡需有序数据的算法，自动排序并弹出轻提示。

### 🎮 Interaction Playground | 交互乐园
- ▶️ Play, ⏸️ Pause, ⏭️ Step, 🔄 Reset  
  动画播放、暂停、单步、重置全掌控
- 🐢～🚀 Adjustable playback speed  
  从慢速推演到极速演示随心而定
- 📊 Stats panel: comparisons, progress, elapsed seconds  
  统计面板实时更新比较次数、步骤进度、执行时间（秒）
- 📝 Status bar + toast keep you informed  
  状态栏与 Toast 双重提示当前状态与建议

---

## 🏁 Quick Start | 快速上手

### ✅ Requirements | 环境要求
- Qt 6.x (verified on 6.2)
- Qt Creator or qmake toolchain

### 🔧 Build & Run
```bash
qmake SearchViz_.pro
make
./SearchViz_
```

Or simply open `SearchViz_.pro` in Qt Creator → Build → Run.  
或在 Qt Creator 中打开 `SearchViz_.pro`，编译并运行即可。

- 📦 **Instant Try-out | 立即体验**  
  解压 `asset/SearchViz.rar` 可直接获得已编译的可执行文件，双击运行即可快速感受效果。

---

## 🧭 Project Tour | 目录漫游

```
SearchViz_
├── asset/                      # Icon & demo GIF 资源
├── mainwindow.*                # 主窗口逻辑
├── datasetvisualizer.*         # 数据柱形可视化
├── searchalgorithmvisualizer.* # 搜索算法驱动 & 动画
├── randomdatagenerator.*       # 随机数据生成器
└── README.md                   # 项目说明
```

---

## 🌱 Roadmap Ideas | 未来计划
- 🧩 增加图结构算法（BFS、DFS、Dijkstra、A*）全景可视化
- 🧬 支持自定义颜色主题与皮肤
- 🌐 集成多语言界面切换
- 📈 数据统计导出报表 / 截图分享

欢迎提出你的创意，我们一起把 SearchViz 打造成数据结构教学神器！

---

## 🤝 Contributing | 如何贡献

1. 🍴 Fork 仓库并创建功能分支  
2. ✏️ 完成改动、附上预览动图或截图  
3. 🔁 发起 Pull Request  

> Tips: 提交前可以运行一遍随机数据 + 全部算法，确认动画顺滑无误。

---

## 📬 Feedback & Contact | 反馈交流
- 💬 Issues: 欢迎通过 GitHub Issues 反馈BUG或需求
- 📸 分享你的课堂或演示截图，让更多人感受可视化的魔力！

---

## 📄 License | 许可证

MIT License – 在保留版权声明的情况下自由使用、改造与传播。

---

Made with ❤️ & caffeine by the SearchViz Team  
愿你在算法世界里，所遇皆可视，所学皆有光。🌌✨



