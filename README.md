# Neon Tank Arena（霓虹坦克竞技场）

一个基于 **C++17 / OpenGL 3.3** 的小型 3D 坦克波次生存游戏：驾驶坦克、切换操控卫星装置，拾取增益道具，在霓虹后处理与动态天空盒效果下对抗敌军波次。

## 核心特性
- 波次刷怪 + 计分（击杀 +100，波次递增，刷怪半径动态变化）
- 敌人类型：哨兵（SENTRY）、突进（RUSHER）、狙击（SNIPER）
- 增益道具掉落：回血/加速/快速射击/护盾（旋转+上下浮动，存在时间有限）
- 霓虹风格渲染：Fresnel 边缘高光、HDR + Bloom、动态网格地面、子弹点光源
- 阴影：方向光与聚光灯 Shadow Map
- 天空盒：星座/流星/陨石雨/漂浮岩体（可在调试面板开关）

## 操作说明

### 菜单（MENU）
- `W/S` 或 `↑/↓`：切换选项（Start Game / Observe Map）
- `Enter`：确认
- `1`：快速开始游戏
- `2`：进入观察模式

### 游戏（GAME）- 坦克
- `W/S`：前进/后退
- `A/D`：车体转向
- `J/L`：炮塔左右转
- `I/K`：炮管俯仰（有角度限制）
- `Space`：开火
- `R`：死亡后重开

### 游戏（GAME）- 卫星（按 `F3` 切换操控目标）
- `F3`：在“坦克/卫星”之间切换操控（切到卫星时坦克无敌；切回坦克后额外无敌约 3 秒）
- `←/→`：改变轨道角度
- `↑/↓`：改变轨道半径
- `Q/E`：升高/降低卫星高度
- `N/M`：旋转卫星
- `Z/X`：缩放卫星

### 观察模式（OBSERVE）
- `W/A/S/D` 或方向键：移动
- `Mouse`：自由观察
- `Q/E` 或 `Space/C`：上升/下降
- `Shift`：加速；`Ctrl`：减速；`Alt`：飞行模式（前进方向含 Y 分量）
- 鼠标滚轮：调整移动速度
- `R`：重置相机位置
- `T`：时间切换（正常/暂停）
- `M`：回到菜单；`Enter`：从观察模式开始游戏

### 调试面板（Debug Panel）
- `F1`：打开/关闭面板（打开时鼠标释放）
- `Esc`：关闭面板；若面板未打开则退出游戏
- `F2`：快速切换“陨石雨”
- 面板内：`↑/↓` 选择，`Enter/Space` 切换；`←/→` 调整曝光；`Backspace` 重置面板配置
- 可开关项：Bloom / 方向光阴影 / 聚光灯阴影 / 天空盒 / 星座 / 流星 / 陨石雨 / 岩体 / Dither / Exposure

## 构建与运行（CMake）

### 环境要求
- CMake `>= 3.15`
- 支持 C++17 的编译器（Windows 推荐 VS2019/VS2022）
- 支持 OpenGL 3.3 的显卡/驱动

### 依赖说明
- `GLFW`、`GLM`：通过 `CMakeLists.txt` 的 `FetchContent` 自动拉取
- `GLAD`、`stb_image`：已随仓库源码提供（分别位于 `includes/glad` / `src/glad.c` 与 `includes/stb_image.h` / `src/stb_image.cpp`）

### 构建步骤
1. 配置：`cmake -S . -B build`
2. 编译：
   - Visual Studio（多配置生成器）：`cmake --build build --config Debug`
   - Ninja/Makefile（单配置生成器）：`cmake --build build`
3. 运行（重要：从项目根目录运行，确保能找到 `assets/`）：
   - VS Debug 默认：`.\build\Debug\NeonTankArena.exe`
   - 若是单配置生成器：`.\build\NeonTankArena.exe`（或 `./build/NeonTankArena`）

## 目录结构
- `src/main.cpp`：主循环、渲染管线（HDR/Bloom/Shadow）、UI、输入与模式切换
- `src/World.cpp` + `includes/World.h`：波次/刷怪/碰撞/掉落与积分
- `includes/Tank.h`、`includes/Enemy.h`、`includes/Projectile.h`：实体逻辑与射击
- `assets/shaders/`：光照/阴影/HDR-Bloom/天空盒/文本 UI shader
- `assets/textures/`：贴图资源

## 常见问题
- **运行后黑屏或缺少贴图/Shader**：请确认运行时工作目录为项目根目录（需要访问 `assets/`）。
- **FetchContent 下载失败**：检查网络；或改用本地安装的 GLFW/GLM 并修改 `CMakeLists.txt`。
