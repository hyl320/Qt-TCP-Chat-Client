# Modern Qt TCP Chat Client (市面级即时通讯客户端)

<div align="center">

![Qt](https://img.shields.io/badge/Qt-5.15.2-41CD52.svg?style=flat-square&logo=qt)
![C++17](https://img.shields.io/badge/C++-17-blue.svg?style=flat-square&logo=c%2B%2B)
![Platform](https://img.shields.io/badge/Platform-Windows%20(MinGW)-lightgrey.svg?style=flat-square&logo=windows)
![License](https://img.shields.io/badge/License-MIT-green.svg?style=flat-square)

**基于 Qt 5.15.2 (C++17) 打造的现代化即时通讯桌面客户端**  
*仿微信/Telegram 左右分立气泡自绘、物理弹簧侧边栏抽屉动效、心跳保活与自动重连自愈机制*

</div>

---

## 🌟 客户端核心亮点

- 💬 **左右分立自绘气泡聊天视图**：
  - 基于 `QListView` + `QStyledItemDelegate` 自定义 `BubbleDelegate` 像素级自绘，无需加载海量原生控件，极大降低内存占用且滚动极为顺滑。
  - 本人发送消息靠右（清爽绿底气泡）、他人消息靠左（纯白底气泡）、系统提示居中（胶囊样式）。
  - 支持多行文本自适应换行计算（`QFontMetrics`），多色系圆形首字母头像与时间戳展示。
- 🚪 **物理弹簧侧边栏抽屉 (Spring Drawer)**：
  - 侧拉式抽屉网络配置面板，彻底告别顶部拥挤繁杂的输入框。
  - 基于 `QPropertyAnimation` 与 `QEasingCurve::OutBack`（经典过冲回弹），实现顺滑的物理弹簧拉门拉出动效。
  - 连接登录成功后自动以弹簧动画收缩归位，最大化主聊天视野。
- 👥 **实时会话隔离与在线用户列表**：
  - 登录成功后全量同步在线用户列表，动态感知其他好友上线（`USER_JOIN`）与离线（`USER_LEAVE`）。
  - 支持大厅全员群聊与点对点一对一私聊，好友间点击即无缝切换会话，各好友历史消息完全隔离存储。
- 🛡️ **心跳保活与智能断线重连**：
  - 内置 10 秒定时发送 `PING` 心跳包，接收服务端 `PONG` 维持链路存活。
  - 异常断线自动开启倒计时重试（每 3 秒发起一次，最多 10 次），连接恢复后**自动重新登录入群**。
- 😃 **便捷输入体验**：
  - 常用 Emoji 快捷点击栏（😀 😂 👍 🎉 ❤️ 🔥 🚀 👏 😎 🤝），点击直达光标位置。
  - 支持 `Enter` 快捷发送、`Shift + Enter` 换行、实时字数统计。

---

## 📁 客户端代码架构

```text
client/Qt-TCP-Chat-Client/
├── src/
│   ├── network/
│   │   ├── TcpClientNet.h       # 核心网络通信层封装 (连接/收发/心跳/断线重连)
│   │   └── TcpClientNet.cpp
│   ├── protocol/
│   │   └── ChatProtocol.h       # 定长包头 (0x5A5A) 帧封装、切分与序列化
│   ├── model/
│   │   └── ChatMessageModel.h   # 消息实体定义与自定义数据角色
│   └── ui/
│       ├── BubbleDelegate.h     # 气泡代理自绘 (抗锯齿圆角/左右对齐/自适应高度)
│       ├── BubbleDelegate.cpp
│       ├── ChatMainWindow.h     # 现代化三栏主聊天窗口界面实现
│       ├── ChatMainWindow.cpp
│       ├── LoginDialog.h        # 独立登录与个性化头像选择弹窗
│       └── LoginDialog.cpp
├── widget.ui                    # 具备侧边栏弹簧抽屉的主窗口界面描述文件
├── widget.h / widget.cpp        # 抽屉动画驱动与网络槽函数响应
├── 120tcpclient.pro             # qmake 工程构建文件
└── main.cpp                     # 客户端主程序入口
```

---

## 🔨 编译构建指南

### 推荐环境
- Qt 5.15.2 (MinGW 64-bit)
- Windows 10 / 11

### 命令行编译步骤
```powershell
cd client/Qt-TCP-Chat-Client
qmake 120tcpclient.pro
mingw32-make -j4

# 启动运行
./release/120tcpclient.exe
```

### Qt Creator IDE 构建
直接打开 `120tcpclient.pro`，选择 MinGW 64-bit 套件，点击左下角绿色三角运行即可。
