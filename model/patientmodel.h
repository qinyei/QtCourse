#ifndef PATIENTMODEL_H
#define PATIENTMODEL_H

#include <QHash>
#include <QSqlTableModel>

/**
 * 患者表的数据模型（Model/View 中的 Model）。
 *
 * 继承 QSqlTableModel 的原因：
 *  - 直接拿到 SQLite 表的可编辑模型，无需手写 SELECT/INSERT 映射；
 *  - 通过重写 data()/headerData() 把「数据库里的取值」翻译成「界面想显示的文字」，
 *    这是 Model/View 最典型的分层：数据库存 1/2，界面显示 男/女，视图代码完全不用管。
 */
class PatientModel : public QSqlTableModel
{
    Q_OBJECT
public:
    enum Column {
        ColId = 0, ColIdCard, ColName, ColSex, ColDob,
        ColHeight, ColWeight, ColPhone, ColAge, ColDoctor, ColCreated
    };

    explicit PatientModel(QObject *parent = nullptr);

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value,
                 int role = Qt::EditRole) override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

    void refresh();                       // 重新 select() + 刷新医生名缓存
    QString doctorName(const QString &doctorId) const;

    static QString sexText(int sex);
    static int     sexValue(const QString &text);

    // 列名（用于日志/提示）
    static QString columnTitle(int column);

private:
    void reloadDoctorCache();

    QHash<QString, QString> m_doctorNames;   // Doctor.ID -> "姓名（科室）"
};

#endif // PATIENTMODEL_H
