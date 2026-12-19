#ifndef CHATPROTOCOL_H
#define CHATPROTOCOL_H

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QStringList>

/**
 * 聊天室应用层协议（server 与 client 共用一份，避免两端各写一套字段名）。
 *
 * 传输格式：一行一条 JSON（Compact 形式 + '\n' 结尾）。
 *   {"type":"login",   "text":"昵称"}                      客户端登录
 *   {"type":"newuser", "username":"昵称"}                  服务器广播：有新人
 *   {"type":"leave",   "username":"昵称"}                  服务器广播：有人离开
 *   {"type":"userlist","userlist":["a","b"]}               服务器广播：当前在线列表
 *   {"type":"message", "sender":"a","text":"内容"}         广播消息
 *   {"type":"private", "sender":"a","to":"b","text":"内容"} 私聊（选做）
 *   {"type":"system",  "text":"提示"}                      服务器系统提示
 *   {"type":"error",   "text":"原因"}                      服务器拒绝/报错
 */
namespace ChatProto {

inline QByteArray encode(const QJsonObject &obj)
{
    return QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
}

inline bool decode(const QByteArray &line, QJsonObject *out)
{
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(line, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return false;
    if (out)
        *out = doc.object();
    return true;
}

inline QString typeOf(const QJsonObject &obj)
{
    return obj.value(QStringLiteral("type")).toString();
}

// ---------------- 客户端发出的 ----------------
inline QByteArray login(const QString &nickname)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), QStringLiteral("login"));
    o.insert(QStringLiteral("text"), nickname);
    return encode(o);
}

inline QByteArray message(const QString &sender, const QString &text)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), QStringLiteral("message"));
    o.insert(QStringLiteral("sender"), sender);
    o.insert(QStringLiteral("text"), text);
    return encode(o);
}

inline QByteArray privateMessage(const QString &sender, const QString &to, const QString &text)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), QStringLiteral("private"));
    o.insert(QStringLiteral("sender"), sender);
    o.insert(QStringLiteral("to"), to);
    o.insert(QStringLiteral("text"), text);
    return encode(o);
}

// ---------------- 服务器发出的 ----------------
inline QByteArray newUser(const QString &name)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), QStringLiteral("newuser"));
    o.insert(QStringLiteral("username"), name);
    return encode(o);
}

inline QByteArray leaveUser(const QString &name)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), QStringLiteral("leave"));
    o.insert(QStringLiteral("username"), name);
    return encode(o);
}

inline QByteArray userList(const QStringList &users)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), QStringLiteral("userlist"));
    QJsonArray arr;
    for (const QString &u : users)
        arr.append(u);
    o.insert(QStringLiteral("userlist"), arr);
    return encode(o);
}

inline QByteArray system(const QString &text)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), QStringLiteral("system"));
    o.insert(QStringLiteral("text"), text);
    return encode(o);
}

inline QByteArray error(const QString &text)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), QStringLiteral("error"));
    o.insert(QStringLiteral("text"), text);
    return encode(o);
}

inline QStringList arrayToStringList(const QJsonValue &v)
{
    QStringList out;
    const QJsonArray arr = v.toArray();
    for (const QJsonValue &x : arr)
        out.append(x.toString());
    return out;
}

} // namespace ChatProto

#endif // CHATPROTOCOL_H
