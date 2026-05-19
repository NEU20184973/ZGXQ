# ZGXQ — 跨平台中国象棋

基于 **Qt 6** + **C++17** + **CMake** 的跨平台中国象棋应用，集成**皮卡鱼引擎**，支持 Windows 10/11 和 Android 8+，完全离线运行。

## 项目结构

```
ZGXQ/
├── CMakeLists.txt                  # 顶层 CMake 配置
├── src/
│   ├── CMakeLists.txt              # 源文件 CMake 配置
│   ├── main.cpp                    # 入口
│   ├── model/
│   │   ├── ChessPiece.h/cpp        # 棋子定义及 SVG/FEN 映射
│   │   ├── ChessBoard.h/cpp        # 棋盘状态、走子规则、Zobrist 哈希
│   │   └── GameState.h/cpp         # 游戏状态机（模式/回合/悔棋/重复检测）
│   ├── engine/
│   │   ├── PikafishEngine.h/cpp    # UCCI 协议通信封装（QProcess）
│   │   └── EngineDeploy.h/cpp      # 跨平台引擎部署
│   ├── view/
│   │   ├── MainWindow.h/cpp        # 主窗口
│   │   ├── BoardView.h/cpp         # QGraphicsView 棋盘视图（输入处理）
│   │   ├── BoardScene.h/cpp        # QGraphicsScene 棋盘场景（SVG 渲染）
│   │   └── ControlPanel.h/cpp      # 控制面板（按钮/下拉框/状态）
│   └── resources/
│       ├── resources.qrc           # Qt 资源文件
│       └── svg/                    # 14 枚棋子 + 棋盘 SVG 矢量图
└── resource/
    └── pikafish/                   # 皮卡鱼引擎文件（按平台存放）
        ├── Windows/                # Windows .exe 引擎
        ├── Android/                # Android armv8 引擎
        ├── Linux/                  # Linux 引擎
        └── MacOS/                  # macOS Apple Silicon 引擎
```

## 构建

### 前置要求

- **Qt 6.x**（含 `Widgets`、`Svg`、`SvgWidgets` 模块）
- **CMake 3.16+**
- **C++17** 编译器（MSVC 2019+ / GCC 9+ / Clang 10+）
- **Android**：Qt 6 for Android + Android NDK + JDK

### Windows

```bash
cmake -B build -G "Visual Studio 17 2022" -DCMAKE_PREFIX_PATH=C:/Qt/6.x.x/msvc2019_64
cmake --build build --config Release
```

构建完成后，引擎文件会自动复制到可执行文件旁边的 `resource/pikafish/` 目录。

### Android

```bash
# 配置 Android 构建
cmake -B build-android \
    -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-26 \
    -DCMAKE_PREFIX_PATH=$QT6_ANDROID/lib/cmake

cmake --build build-android

# 使用 Qt 工具生成 APK
androiddeployqt --input build-android/android-ZGXQ-deployment-settings.json --output build-android/android-build --android-platform android-34
```

## 关键设计说明

### 1. resource 文件夹组织

引擎文件（`resource/pikafish/`）**不**编入 `.qrc`，原因：

- 引擎二进制体积大（每个约 2-5 MB），编入 `.qrc` 会使其全部加载到内存
- 不同平台需要不同的二进制，编入 `.qrc` 后无法按需选择
- Android 下需要将引擎提取到可执行私有目录并设置 `chmod +x`

**Windows**：CMake 的 `POST_BUILD` 脚本将整个 `resource/` 目录复制到 exe 旁边的 `resource/` 中。应用运行时通过 `QCoreApplication::applicationDirPath() + "/resource/pikafish/"` 拼接路径找到引擎。

**Android**：引擎文件需要打包进 APK 的 `assets/` 目录。CMake 构建脚本将 `resource/pikafish/` 复制到 `android-build/assets/engines/`。

### 2. 跨平台引擎部署逻辑（EngineDeploy）

`EngineDeploy` 类负责：

| 平台 | 行为 |
|------|------|
| **Windows** | `applicationDirPath() + "resource/pikafish/Windows/pikafish-sse41-popcnt.exe"`，若不存在则尝试开发路径 `"../../resource/..."` |
| **Android** | 检查私有数据目录 `AppLocalDataLocation/engines/` 是否有引擎；若无，从 APK `assets:/engines/` 复制过去，然后 `QFile::setPermissions()` 设置 `chmod 755` |
| **Linux** | 类似 Windows，从可执行文件旁或开发路径查找 |
| **macOS** | 类似 Windows，额外检查 `.app` Bundle 的 `Resources/` 目录 |

**引擎选择**：默认使用最兼容的引擎版本（Windows 用 `sse41-popcnt`，Android 用 `armv8`，Linux 用 `sse41-popcnt`，macOS 用 `apple-silicon`）。未来可扩展 CPUID 检测选择 AVX2 等优化版本。

### 3. Android assets 打包与首次运行释放

1. **构建时**：CMake 将 `resource/pikafish/` 下的引擎文件复制到 APK `assets/engines/` 目录
2. **首次运行**：应用调用 `EngineDeploy::deployEngine()`，检测到私有目录无引擎文件
3. **提取**：`QFile("assets:/engines/Android/pikafish-armv8")` → `copy()` 到 `AppLocalDataLocation/engines/Android/pikafish-armv8`
4. **权限**：`QFile::setPermissions()` 设置 Owner/Group/Other 的 Read + Execute 权限
5. **后续运行**：直接使用已提取的引擎文件，无需重复提取

**启动失败降级**：若引擎部署失败（文件缺失、权限错误等），`MainWindow` 调用 `ControlPanel::setAiAvailable(false)` 禁用/隐藏人机对战功能，仅保留人人对战模式。

### 4. UCCI 协议通信（PikafishEngine）

- 使用 `QProcess` 启动引擎子进程，通过**标准输入/输出**通信
- 异步读取：连接 `readyReadStandardOutput` 信号，逐行解析 UCCI 协议响应
- 支持命令：`ucci`、`setoption`、`isready`、`position fen`、`go movetime`、`go depth`、`stop`、`quit`
- 难度控制：`setoption name UCCI_ELO value <elo>`（15 级映射，100~3000）
- AI 行棋时间模式：
  - **立刻执行**：收到 `bestmove` 后立即发送信号
  - **模拟人类棋手**：收到 `bestmove` 后随机延迟 1~10 秒再执行

### 5. MVC 架构

- **Model**：`ChessBoard`、`ChessPiece`、`GameState` — 不依赖任何 Qt Widgets
- **View**：`BoardView`、`BoardScene`、`ControlPanel` — 负责渲染和用户输入
- **Controller**：`MainWindow` — 连接 Model 和 View 的信号/槽，处理游戏流程

### 6. 走子规则实现

全部中国象棋规则在 `ChessBoard` 中实现：

- ✅ 马脚（蹩马腿）：直走一步的"腿"上有棋子则不能向该方向跳
- ✅ 象田 + 塞象眼：斜走一步的"眼"上有棋子则不能走该方向，且象不能过河
- ✅ 将帅对面：两王在同一列且之间无棋子遮挡 → 非法局面
- ✅ 炮需炮架：移动时不需炮架，吃子时必须跳过恰好一个棋子
- ✅ 兵/卒：未过河只能前进，过河后可前进或横走，不能后退
- ✅ 困毙（无子可走）：无合法走子方判负
- ✅ 重复局面判和：Zobrist 哈希追踪，三次重复 → 和棋
- ✅ 五十回合规则：100 个半回合无吃子且无兵移动 → 和棋

### 7. 棋子与棋盘渲染

- 全部棋子使用 **SVG 矢量图**（14 个文件），通过 `QGraphicsSvgItem` 渲染
- 棋盘底板使用 `QGraphicsScene` 基本绘图（直线、椭圆、文字）
- `QGraphicsView` 自动处理缩放：`fitInView(sceneRect(), Qt::KeepAspectRatio)`
- 支持桌面鼠标和移动端触摸操作（通过 `QGraphicsView::mousePressEvent`）
- 选中高亮 + 合法走位绿色圆点标记
- AI 思考时半透明遮罩 + "AI 思考中…" 文字

### 8. 难度等级映射（15 级）

| 等级名称 | ELO | | 等级名称 | ELO |
|----------|-----|---|----------|-----|
| 学徒1级 | 100 | | 业余6段 | 1400 |
| 学徒2级 | 200 | | 业余7段 | 1600 |
| 学徒3级 | 300 | | 业余8段 | 1800 |
| 业余1段 | 400 | | 业余9段 | 2000 |
| 业余2段 | 600 | | 普通职业 | 2300 |
| 业余3段 | 800 | | 一线职业 | 2600 |
| 业余4段 | 1000 | | 世界冠军 | 3000 |
| 业余5段 | 1200 | | | |

## 许可

本项目代码部分为学习/研究用途。皮卡鱼引擎版权归其原作者所有，详见 `resource/pikafish/权重授权协议.txt`。
