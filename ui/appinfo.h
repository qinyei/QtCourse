#ifndef APPINFO_H
#define APPINFO_H

#include <QString>

/**
 * 开发者信息。
 * 实验要求：界面的某个位置必须显示开发者学号与姓名。
 * 这里集中定义，界面统一从 AppInfo 取值，避免到处硬编码。
 */
namespace AppInfo {

inline QString studentName() { return QStringLiteral("廖鑫宇"); }
inline QString studentId()   { return QStringLiteral("2024414290321"); }
inline QString className()   { return QStringLiteral("软件3班"); }

// 形如 "学号 2024414290321 · 姓名 廖鑫宇（软件3班）"
inline QString banner()
{
    return QStringLiteral("学号 %1 · 姓名 %2 · %3")
            .arg(studentId(), studentName(), className());
}

} // namespace AppInfo

#endif // APPINFO_H
