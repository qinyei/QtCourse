#include "patientmodel.h"

#include "service/queryservice.h"

#include <QPair>
#include <QSqlRecord>
#include <QSqlError>
#include <QColor>

PatientModel::PatientModel(QObject *parent)
    : QSqlTableModel(parent, QSqlDatabase::database(QStringLiteral("app_conn")))
{
    setTable(QStringLiteral("Patient"));
    // OnRowChange：表格里用代理改完一个单元格，离开该行时立刻提交到数据库，
    // 这样「改完 → 点刷新 → 读回」能直接验证数据真的落库了（OnManualSubmit 需要显式提交，
    // 初学者极易误以为改成功而数据库其实没变）。
    setEditStrategy(QSqlTableModel::OnRowChange);
    setSort(ColId, Qt::AscendingOrder);
    refresh();
}

QString PatientModel::sexText(int sex)
{
    return sex == 2 ? QStringLiteral("女") : QStringLiteral("男");
}

int PatientModel::sexValue(const QString &text)
{
    return text.trimmed() == QStringLiteral("女") ? 2 : 1;
}

QString PatientModel::columnTitle(int column)
{
    switch (column) {
    case ColId:      return QStringLiteral("编号");
    case ColIdCard:  return QStringLiteral("身份证号");
    case ColName:    return QStringLiteral("姓名");
    case ColSex:     return QStringLiteral("性别");
    case ColDob:     return QStringLiteral("出生日期");
    case ColHeight:  return QStringLiteral("身高(cm)");
    case ColWeight:  return QStringLiteral("体重(kg)");
    case ColPhone:   return QStringLiteral("手机号");
    case ColAge:     return QStringLiteral("年龄");
    case ColDoctor:  return QStringLiteral("就诊医生");
    case ColCreated: return QStringLiteral("建档时间");
    default:         return QString();
    }
}

void PatientModel::reloadDoctorCache()
{
    m_doctorNames.clear();
    const QList<QPair<QString, QString> > list = QueryService::doctors();
    for (const QPair<QString, QString> &p : list)
        m_doctorNames.insert(p.first, p.second);
}

void PatientModel::refresh()
{
    reloadDoctorCache();
    select();
    while (canFetchMore())
        fetchMore();
}

QString PatientModel::doctorName(const QString &doctorId) const
{
    if (doctorId.isEmpty())
        return QStringLiteral("未指定");
    // 医生可能已被删除：找不到时退回 ID，避免显示空白
    return m_doctorNames.value(doctorId, doctorId);
}

QVariant PatientModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    if (role == Qt::DisplayRole || role == Qt::EditRole) {
        switch (index.column()) {
        case ColSex: {
            const int sex = QSqlTableModel::data(index, Qt::EditRole).toInt();
            return (role == Qt::EditRole) ? QVariant(sex) : QVariant(sexText(sex));
        }
        case ColDoctor:
            return doctorName(QSqlTableModel::data(index, Qt::EditRole).toString());
        case ColHeight:
        case ColWeight: {
            const QVariant v = QSqlTableModel::data(index, Qt::EditRole);
            if (!v.isValid() || v.isNull())
                return QStringLiteral("—");
            return (role == Qt::EditRole) ? v : QVariant(QString::number(v.toDouble(), 'f', 1));
        }
        case ColAge: {
            const QVariant v = QSqlTableModel::data(index, Qt::EditRole);
            return v.isValid() ? v : QVariant(QStringLiteral("—"));
        }
        default:
            break;
        }
    }

    if (role == Qt::TextAlignmentRole) {
        switch (index.column()) {
        case ColSex: case ColAge: case ColHeight: case ColWeight:
            return int(Qt::AlignCenter);
        default:
            return int(Qt::AlignVCenter | Qt::AlignLeft);
        }
    }

    if (role == Qt::ForegroundRole && index.column() == ColDoctor) {
        // 未指定医生用灰色，方便一眼看出数据缺口
        const QString id = QSqlTableModel::data(index, Qt::EditRole).toString();
        if (id.isEmpty())
            return QColor(0x9e, 0x9e, 0x9e);
    }

    return QSqlTableModel::data(index, role);
}

bool PatientModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (role != Qt::EditRole && role != Qt::DisplayRole)
        return false;

    if (index.column() == ColSex) {
        int sex = 0;
        const QString text = value.toString().trimmed();
        if (text == QStringLiteral("男") || text == QStringLiteral("女"))
            sex = sexValue(text);
        else
            sex = value.toInt();
        return QSqlTableModel::setData(index, sex, Qt::EditRole);
    }
    return QSqlTableModel::setData(index, value, Qt::EditRole);
}

QVariant PatientModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole) {
        const QString title = columnTitle(section);
        if (!title.isEmpty())
            return title;
    }
    if (orientation == Qt::Horizontal && role == Qt::TextAlignmentRole)
        return int(Qt::AlignLeft | Qt::AlignVCenter);
    return QSqlTableModel::headerData(section, orientation, role);
}

Qt::ItemFlags PatientModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags f = QSqlTableModel::flags(index);
    if (!index.isValid())
        return f;

    switch (index.column()) {
    case ColId:          // 主键不允许在表格里直接改
    case ColCreated:     // 建档时间由数据库默认值/触发器维护
    case ColAge:         // 年龄由出生日期换算，只在对话框里填写
        f &= ~Qt::ItemIsEditable;
        break;
    default:
        break;
    }
    return f;
}
