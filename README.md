# 医院诊疗系统 —— 用户信息管理（实验三）

Qt SQL 数据库模块 + Model/View 结构的课程实验。MVC 分层：数据库层 / 数据访问层 / 模型层 / 视图层。

## 功能

| 模块 | 说明 |
|---|---|
| 登录控制 | 用户名+口令查 `User` 表校验；「账号不存在」与「密码错误」分开提示；连续失败计数 |
| 患者管理 | 列表显示、多字段模糊查询（姓名/身份证/手机号/编号）、新增、修改、删除（二次确认） |
| 自定义代理 | 表格内双击即可编辑：性别是下拉框、出生日期是日历选择器，改完立刻落库 |
| 通用查询 | `QSqlQuery` 预处理语句 + 绑定参数，一条 SQL 覆盖四个检索字段，结果由 `QSqlQueryModel` 承载 |
| 科室管理（选做） | 增删改查 + 关键字查询 |
| 医生管理（选做） | 增删改查，所属科室为下拉框，列表显示关联科室名 |
| 操作记录（选做） | 登录/新增/修改/删除全部写入 `History`，可在页面按关键字查询 |

## 目录结构

```
hospital-lab3/
├── hospital.pro              qmake 工程文件（QT += sql widgets）
├── main.cpp                  程序入口：解析 --db=、连接失败提示、全局样式
├── db/
│   ├── database.h/.cpp       数据库连接单例 + 建表 + 演示数据
├── service/
│   └── queryservice.h/.cpp   数据访问层：登录、患者增删改查、通用查询 SQL、操作日志
├── model/
│   ├── patientmodel.h/.cpp   QSqlTableModel 子类：把库里的 1/2 翻译成 男/女、医生 ID 翻译成姓名
│   └── delegates.h/.cpp      自定义代理：SexDelegate（下拉框）、DateDelegate（日历）
├── ui/
│   ├── appinfo.h             开发者学号/姓名/班级（界面统一取用）
│   ├── mainwindow.h/.cpp     QStackedWidget 承载全部页面，信号连线、状态栏
│   ├── loginpage.h/.cpp      登录页
│   ├── homepage.h/.cpp       欢迎页：科室/医生/患者三个模块卡片
│   ├── patientpage.h/.cpp    患者管理页
│   ├── crudpage.h/.cpp       通用表格管理页（医生/科室/操作记录共用）
│   └── formdialog.h/.cpp     描述式表单对话框（字段定义 → 控件 + 校验）
└── sql/
    └── schema.sql            建表脚本（与 database.cpp 等价，便于查看/重建）
```

## 构建

```bash
# Qt 5.12.12 + MinGW 7.3（本机环境）
cd hospital-lab3
mkdir build && cd build
qmake ..            # 或 qmake ../hospital.pro
mingw32-make -j8
./release/hospital.exe
```

Qt 6 迁移：把 `.pro` 的 `QT += core gui widgets sql` 保留即可（代码只用 Qt5/Qt6 通用 API），
用 Qt 6 的 kit 重新 `qmake` + `mingw32-make`（或 `cmake` 工程同样可行）。

## 运行说明

- 数据库为 SQLite 单文件库，默认在可执行文件同目录生成 `hospital.db`，首次运行自动建表并写入演示数据。
- 演示账号：`admin / 123456`（管理员）、`doctor01 / 123456`（医生）。
- 指定数据库路径（也用于演示「连接失败」异常场景）：

```bash
hospital.exe --db=D:/data/hospital.db
hospital.exe --db=Z:/no_such_disk/hospital.db   # 会弹出明确的失败提示
```

- 开发者信息（学号/姓名/班级）集中定义在 `ui/appinfo.h`，显示在每个页面的右上角与主窗口状态栏。

## 说明

- 口令在演示库中是明文，正式系统应改为加盐哈希（见实验报告「实验总结」）。
- `DELETE` 受 SQLite 外键约束：删除被患者/医生引用的科室会被拒绝并给出原因。
