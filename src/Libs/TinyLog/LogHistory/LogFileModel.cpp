#include "LogFileModel.h"

LogFileModel::LogFileModel(QObject *parent) :
    QAbstractTableModel(parent)
{
    m_pFileHelper = LogFileHelper::Ptr(new LogFileHelper, &LogFileHelper::deleteLater);
    connect(m_pFileHelper.data(), SIGNAL(sigProcessStateChanged(int)),
            this, SLOT(onProcessChanged(int)));
}

LogFileModel::~LogFileModel(void)
{
}

/*!
   \reimp
   \brief 取得数据索引 \c parent 所包含的总行数。
 */
int LogFileModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return m_pFileHelper->rowCount();
}

/*!
   \reimp
   \brief 取得数据索引 \c parent 所包含的总列数。
 */
int LogFileModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return m_pFileHelper->columnCount();
}

/*!
   \reimp
   \brief 根据数据索引 \c index 及数据类型 \c role 取得数据。
 */
QVariant LogFileModel::data(const QModelIndex &index, int role) const
{
    switch (role)
    {
        case Qt::TextAlignmentRole:
            return Qt::AlignCenter;
        case Qt::ToolTipRole:
        case Qt::DisplayRole:
        case Qt::AccessibleTextRole:
            return m_pFileHelper->textAt(index.row(), index.column());
        case Qt::TextColorRole:
            break;
        case Qt::BackgroundColorRole:
            break;
        case eRawStringRole:
            return m_pFileHelper->getSourceText(index.row());
        default:
            break;
    }

    return QVariant();
}

/*!
   \reimp
   \brief 根据表头索引 \c section 、表头方向 \c orientation 及数据类型 \c role 取得表头数据。
 */
QVariant LogFileModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (Qt::Vertical == orientation)
    {
        switch (role)
        {
            case Qt::TextAlignmentRole:
                return Qt::AlignCenter;
            case Qt::DisplayRole:
                // 显示序号
                return QString::number(section + 1);
            default:
                break;
        }
    }
    else
    {
        switch (role)
        {
            case Qt::TextAlignmentRole:
                return Qt::AlignCenter;
            case Qt::DisplayRole:
            case Qt::EditRole:
            case Qt::AccessibleTextRole:
                return m_pFileHelper->columnTextAt(section);
            default:
                break;
        }
    }

    return QAbstractTableModel::headerData(section, orientation, role);
}

/*!
   \brief 取得文件辅助类
 */
QSharedPointer<LogFileHelper> LogFileModel::getFileHelper(void) const
{
    return m_pFileHelper;
}

/*!
   \brief 接收辅助类处理状态变更新信号，
        用于数据变更后重设界面
   \sa AbstractFileHelper::ProcessState
 */
void LogFileModel::onProcessChanged(int state)
{
    switch (state)
    {
        case AbstractFileHelper::eProcessing:
            beginResetModel();
            break;
        case AbstractFileHelper::eFinished:
            endResetModel();
            break;
        default:
            break;
    }
}
