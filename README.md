# 多线程多用户聊天室（实验四）

Qt 网络编程 + 多线程：C/S 模型的聊天室。服务器用 `QTcpServer` + `QThreadPool`（每个连接一个
`QRunnable` 任务），客户端用异步 `QTcpSocket` + `QStackedWidget` 两页界面，报文为一行一条 JSON。

## 功能

| 模块 | 说明 |
|---|---|
| 服务器 | 监听指定端口，多客户端并发；启动/停止由界面按钮控制；实时日志（连接、登录、JSON、广播、下发） |
| 登录 | 客户端填服务器 IP/端口/昵称，登录后进入聊天室；昵称重复被拒绝并提示 |
| 广播 | 任意客户端发消息，服务器广播给所有在线成员（发送者也会收到回显，界面不重复显示） |
| 私聊（选做） | 在右侧用户列表选中某人再发送，服务器只转发给目标与该客户端 |
| 线程池（选做） | 每个客户端连接 = 一个 `ClientTask`（`QRunnable`），在 `QThreadPool` 里并发执行 |
| 在线列表 | 任何人加入/退出（含异常断开）都会广播新的 `userlist`，所有客户端界面同步 |
| 异常处理 | 连接失败/超时提示；服务器停止后客户端回到登录页并提示；粘包/半包按行缓冲处理 |

## 目录结构

```
chatapp/
├── chatroom.pro              subdirs 工程（server + client）
├── shared/chatprotocol.h     应用层协议：JSON 编码/解码 + 各类报文构造（两端共用）
├── server/
│   ├── server.pro
│   ├── main.cpp              入口（--port= --autostart --x/y/w/h）
│   ├── servercore.h/.cpp     QTcpServer + 线程池 + 线程安全的在线表 + 广播/私聊分发 + 日志
│   ├── clienttask.h/.cpp     每个连接一个 QRunnable：线程内建 socket、收发、解析、注销
│   └── serverwindow.h/.cpp   服务器界面（端口、启动/停止、在线人数、日志）
├── client/
│   ├── client.pro
│   ├── main.cpp              入口（--ip= --port= --nick= --x/y/w/h）
│   └── clientwindow.h/.cpp   登录页 + 聊天页；异步 socket；用户列表；私聊
└── tests/
    └── test_server.py        协议级并发/异常测试（14 项，自己拉起服务器跑）
```

## 构建

```bash
cd chatapp
mkdir build && cd build
qmake ../chatroom.pro
mingw32-make -j8
# 产物：build/server/release/chatserver.exe、build/client/release/chatclient.exe
```

> ⚠️ subdirs 工程里 qmake 会生成带**绝对路径**的 Makefile 规则，如果项目所在路径含中文，
> 这条路径会被写成 `?`（qmake 对非 ASCII 路径的处理缺陷）导致 `mingw32-make` 报
> `Cannot find file`。**放到纯英文路径再构建**（本机放在 `D:\dsh-work\qt4\chatapp`）。
> 单工程（非 subdirs）不受影响。

运行需要把 Qt 运行库跟 exe 放一起：`windeployqt --release chatserver.exe`（客户端同理）。

## 运行

```bash
chatserver.exe --port=12345 --autostart        # 服务器（也可以不带参数，点界面上的「启动服务器」）
chatclient.exe --ip=127.0.0.1 --port=12345 --nick=wliu    # 客户端，多开几个不同昵称
```

界面操作：客户端填 IP/端口/昵称 →「登录聊天室」→ 聊天页；输入框回车或点「发送」广播；
在右侧用户列表点中某人再发送 = 私聊；「退出」断开并回到登录页。

## 线程模型（实验要求的重点）

- **服务器主线程**：`QTcpServer::incomingConnection(qintptr)` 收到新连接后把**裸描述符**交给线程池；
  主线程只负责这段，不碰 socket 读写。
- **线程池（QThreadPool，上限 16 线程）**：每个连接一个 `ClientTask`，在自己的线程里
  `new QTcpSocket()` + `setSocketDescriptor()`，之后所有读写、JSON 解析都在这个线程；
  用 `waitForReadyRead(20)` 做阻塞读，间隔检查退出标志。
- **跨线程通信**：共享的在线用户表（`QHash<QString, ClientTask*>`）由 `QMutex` 保护；
  给某个连接发数据只能调 `ClientTask::enqueue()`（加锁写发送队列），由该连接自己的线程取出写出；
  日志和在线人数通过 `ServerCore` 的 Qt 信号（跨线程自动排队）送到界面线程。
- **客户端**：只有一个 GUI 线程，`QTcpSocket` 全程异步（`readyRead`/`connected`/`disconnected`），
  从不调用阻塞式 `waitForXxx`，所以收发消息时界面不卡。

## 测试

```bash
python tests/test_server.py --port 12399
```

14 项自动断言（会自己拉起服务器、跑完自动关闭）：3 客户端上线用户列表一致、广播各端恰好 1 条、
私聊只给目标、重复昵称拒绝、主动退出广播 leave + 新列表、异常断开（SO_LINGER=0 发 RST）也能清理、
连发 200 条不丢且保序、粘包两条都能解析、服务器停止后连接断开。
