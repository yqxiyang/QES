#include "LogFileFilterModel.h"

LogFileFilterModel::LogFileFilterModel(LogFileModel *model, QObject *parent)
    : QAbstractProxyModel(parent)
    , m_bFilterRowEnable(false)
    , m_bFilterColEnable(false)
    , m_pModel(nullptr)
{
    setSourceModel(model);
    m_pFinder = new LogFileFinder(this);
}

LogFileFilterModel::~LogFileFilterModel(void)
{
    // 中断查询
    m_pFinder->cancel();
}

/*!
   \brief 设置源数据模型
 */
void LogFileFilterModel::setSourceModel(LogFileModel *sourceModel)
{
    beginResetModel();

    if (m_pModel)
    {
        disconnect(m_pModel, SIGNAL(modelAboutToBeReset()), this, SLOT(onBeginResetModel()));
        disconnect(m_pModel, SIGNAL(modelReset()), this, SLOT(onEndResetModel()));
    }

    QAbstractProxyModel::setSourceModel(sourceModel);
    m_pModel = sourceModel;

    if (m_pModel)
    {
        connect(m_pModel, SIGNAL(modelAboutToBeReset()), this, SLOT(onBeginResetModel()));
        connect(m_pModel, SIGNAL(modelReset()), this, SLOT(onEndResetModel()));
    }
    endResetModel();
}

/*!
   \brief 设置文件过滤正则表达式
 */
void LogFileFilterModel::setFileFilter(const QString &strReg)
{
    // 进行分支过滤
    if (strReg.isEmpty())
    {
        if (!m_bFilterRowEnable)
        {
            return;
        }
        m_bFilterRowEnable = false;
    }
    else if (strReg == m_strReg)
    {
        if (m_bFilterRowEnable)
        {
            return;
        }
    }
    else
    {
        m_bFilterRowEnable = true;
    }
    m_strReg = strReg;

    // 重设数据模型
    QList<uint> findRows;
    if (m_bFilterRowEnable)
    {
        bool bOk = false;
        findRows = m_pFinder->findInFile(strReg, m_pModel->getFileHelper(), &bOk);
        if (!bOk)
        {
            m_strReg.clear();
            m_bFilterRowEnable = false;
        }
    }

    beginResetModel();
    m_lstAcceptRow.swap(findRows);
    endResetModel();
}

/*!
   \brief 将当前数据模型索引映射至源数据索引
 */
QModelIndex LogFileFilterModel::mapToSource(const QModelIndex &proxyIndex) const
{
    if (!(m_bFilterRowEnable | m_bFilterColEnable))
    {
        return m_pModel->index(proxyIndex.row(),
                               proxyIndex.column(),
                               proxyIndex.parent());
    }

    if (proxyIndex.isValid())
    {
        int row = proxyIndex.row();
        if (m_bFilterRowEnable)
        {
            if (0 <= row && row < m_lstAcceptRow.size())
            {
                row = m_lstAcceptRow.at(row);
            }
        }

        int column = proxyIndex.column();
//        if (m_bFilterColEnable)
//        {
//            if ()
//            {

//            }
//        }

        return m_pModel->index(row, column, proxyIndex.parent());
    }

    return QModelIndex();
}

/*!
   \brief 从源数据索引映射为当前数据模型索引
 */
QModelIndex LogFileFilterModel::mapFromSource(const QModelIndex &sourceIndex) const
{
    if (!m_bFilterRowEnable)
    {
        return m_pModel->index(sourceIndex.row(),
                               sourceIndex.column(),
                               sourceIndex.parent());
    }

    if (sourceIndex.isValid())
    {
        // 查询是否存在允许的行 log2n
        auto findItr = std::find(m_lstAcceptRow.begin(), m_lstAcceptRow.end(), sourceIndex.row());
        if (findItr != m_lstAcceptRow.end())
        {
            return m_pModel->index((*findItr), sourceIndex.column(), sourceIndex.parent());
        }
    }
    return QModelIndex();
}

/*!
   \brief 返回表头数据
        此过滤模型会将纵向表头的数据进行转换，以显示行号
 */
QVariant LogFileFilterModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    // 处理纵向数据，使得行号与源数据匹配
    if (Qt::Vertical == orientation)
    {
        if (0 <= section && section < m_lstAcceptRow.size())
        {
            section = m_lstAcceptRow.at(section);
        }
    }

    if (m_pModel)
    {
        // 不过滤表头数据
        return m_pModel->headerData(section, orientation, role);
    }
    return QVariant();
}

/*!
   \brief 根据 \c row \c column \c parent 创建数据索引
 */
QModelIndex LogFileFilterModel::index(int row, int column, const QModelIndex &parent) const
{
    if (0 <= row && 0 <= column &&
            row < rowCount(parent) && column < columnCount(parent))
    {
        return createIndex(row, column);
    }
    else
    {
        return QModelIndex();
    }
}

/*!
   \brief 返回 \c child 节点的父节点
 */
QModelIndex LogFileFilterModel::parent(const QModelIndex &child) const
{
    Q_UNUSED(child);
    return QModelIndex();
}

/*!
   \brief 返回总行数
 */
int LogFileFilterModel::rowCount(const QModelIndex &parent) const
{
    if (m_bFilterRowEnable)
    {
        return m_lstAcceptRow.size();
    }

    if (m_pModel)
    {
        return m_pModel->rowCount(parent);
    }
    return 0;
}

/*!
   \brief 返回总列数
 */
int LogFileFilterModel::columnCount(const QModelIndex &parent) const
{
    if (m_pModel)
    {
        return m_pModel->columnCount(parent);
    }
    return 0;
}

void LogFileFilterModel::onBeginResetModel(void)
{
    beginResetModel();
}

void LogFileFilterModel::onEndResetModel(void)
{
    endResetModel();
}
