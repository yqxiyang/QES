#include "LogWidget.h"

#include <QBoxLayout>
#include <QGroupBox>
#include <QTableView>
#include <QHeaderView>
#include <QAction>
#include <QClipboard>
#include <QApplication>
#include <QMessageBox>

#include "LogTask.h"
#include "TinyLog.h"

/*!
   \class LogModel
   \inmodule TinyLogModule
   \brief 日志数据模型，用于维护日志展示控件的数据
 */

/*!
   \enum LogModel::Column
        用于区分日志列类型的枚举，每列显示不同类型数据
   \value DateTime
        日志时间列
   \value Level
        日志等级列，显示调试、信息、警告、严重等等级文本
   \value Message
        日志信息列
   \value ColumnCount
        日志总列数
 */

/*!
   \brief 构造函数, \a parent 为 Qt 父类
 */
LogModel::LogModel(QObject *parent)
    : QAbstractTableModel(parent)
    , m_nMaxCount(5000)
{
}

/*!
   \brief 析构函数
 */
LogModel::~LogModel()
{
}

/*!
   \brief 取得数据总行数. \a parent unused
 */
int LogModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return m_lstMsgData.size();
}

/*!
   \brief 返回数据总列数 LogModel::ColumnCount . \a parent unused
 */
int LogModel::columnCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return int(ColumnCount);
}

/*!
   \brief 根据数据索引 \a index 及数据类型 \a role 取得数据。
 */
QVariant LogModel::data(const QModelIndex &index, int role) const
{
    LogMessage::Ptr msgPtr = m_lstMsgData.at(index.row());

    switch (role)
    {
        case Qt::TextAlignmentRole:
            switch (Column(index.column()))
            {
                case Column::DateTime:
                case Column::Level:
                    return Qt::AlignCenter;
                default:
                    return int(Qt::AlignLeft | Qt::AlignVCenter);
            }
            break;
        case Qt::DisplayRole:
        case Qt::AccessibleTextRole:
            switch (Column(index.column()))
            {
                case Column::DateTime:
                    return msgPtr->m_DateTime.toString(sc_strDateTimeFormat);
                case Column::Level:
                    // 转换等级名称
                    return m_hashLvlToData[msgPtr->m_nLevel].m_Name;
                case Column::Message:
                    return msgPtr->m_strMessage;
                default:
                    break;
            };
            break;
        case Qt::FontRole:
            return m_hashLvlToData[msgPtr->m_nLevel].m_TextFont;
        case Qt::ForegroundRole:
        {
            const LogItemData &logDat = m_hashLvlToData[msgPtr->m_nLevel];
            if (logDat.m_TextColor.isValid())
            {
                return logDat.m_TextColor;
            }
        }
            break;
        case Qt::BackgroundRole:
        {
            const LogItemData &logDat = m_hashLvlToData[msgPtr->m_nLevel];
            if (logDat.m_Background.isValid())
            {
                return logDat.m_Background;
            }
        }
            break;
        case Qt::UserRole:
            switch (Column(index.column()))
            {
                case Column::DateTime:
                    return msgPtr->m_DateTime;
                case Column::Level:
                    return msgPtr->m_nLevel;
                case Column::Message:
                    return msgPtr->m_strMessage;
                default:
                    break;
            };
            break;
        default:
            return QVariant();
    }

    return QVariant();
}

/*!
   \brief 根据表头索引 \a section 、表头方向 \a orientation 及数据类型 \a role 取得表头数据。
 */
QVariant LogModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Vertical)
    {
        return QAbstractTableModel::headerData(section, orientation, role);
    }

    switch (role)
    {
        case Qt::TextAlignmentRole:
            return Qt::AlignCenter;
        case Qt::DisplayRole:
        case Qt::EditRole:
        case Qt::AccessibleTextRole:
            switch (Column(section))
            {
                case Column::DateTime:
                    return tr("时间");
                case Column::Level:
                    return tr("级别");
                case Column::Message:
                    return tr("信息");
                default:
                    break;
            }
        default:
            break;
    }

    return QAbstractTableModel::headerData(section, orientation, role);
}

/*!
   \brief 根据传入的 \a date , \a lvl , \a msg 添加日志信息，自动更新至界面。
 */
void LogModel::addMessage(QDateTime date, int lvl, const QString &msg)
{
    beginInsertRows(QModelIndex(), rowCount(), rowCount());
    m_lstMsgData.append(LogMessage::Ptr(new LogMessage(date, lvl, msg)));
    endInsertRows();

    checkLimit();
}

/*!
   \brief 清空当前日志模式存储的所有数据
 */
void LogModel::clear()
{
    beginResetModel();
    m_lstMsgData.clear();
    endResetModel();
}

/*!
   \brief 设置最大的日志总行数 \a count
 */
void LogModel::setMaxCount(int count)
{
    m_nMaxCount = count;
    checkLimit();
}

/*!
   \brief 根据传入的 \a hashLvlToData 重置日志配置
 */
void LogModel::resetLogItemData(const QHash<int, LogItemData> &hashLvlToData)
{
    m_hashLvlToData = hashLvlToData;
}

/*!
   \brief 校验数据总行数，是否需要是释放之前的数据
 */
void LogModel::checkLimit()
{
    if (m_lstMsgData.size() > m_nMaxCount)
    {
        int removeCount = m_lstMsgData.size() - m_nMaxCount;
        beginRemoveRows(QModelIndex(), 0, removeCount - 1);
        m_lstMsgData.erase(m_lstMsgData.begin(), m_lstMsgData.begin() + removeCount);
        endRemoveRows();
    }
}

/// LogModel


/*!
   \class LogWidget
   \inmodule TinyLogModule
   \brief 日志界面构件，用于展示日志数据，
        自动接收文本日志事件并更新日志
 */

/*!
   \property LogWidget::category
   \brief 日志分类
 */

/*!
   \property LogWidget::baseColor
   \brief 日志展示表格基本背景颜色，用于显示默认的背景
 */

/*!
   \property LogWidget::alternateBaseColor
   \brief 日志展示表格交替背景颜色，用于显示交替的背景颜色
 */

/*!
   \brief 构造函数, \a parent 为 Qt 父类
 */
LogWidget::LogWidget(QWidget *parent) :
    QFrame(parent)
{
    init();
}

/*!
   \brief 析构函数
 */
LogWidget::~LogWidget()
{
}

/*!
   \brief 返回日志展示表格的基础背景颜色，区分于交替背景颜色
 */
QColor LogWidget::baseColor() const
{
    return m_pCtxTableView->palette().color(QPalette::Base);
}

/*!
   \brief 设置日志展示表格的基础背景颜色，区分于交替背景颜色
 */
void LogWidget::setBaseColor(const QColor &color)
{
    QPalette pal = m_pCtxTableView->palette();
    pal.setColor(QPalette::Base, color);
    m_pCtxTableView->setPalette(pal);
}

/*!
   \brief 返回日志展示表格的交替背景颜色，区分于基础背景颜色
 */
QColor LogWidget::alternateBaseColor() const
{
    return m_pCtxTableView->palette().color(QPalette::AlternateBase);
}

/*!
   \brief 设置日志展示表格的交替背景颜色，区分于基础背景颜色
 */
void LogWidget::setAlternateBaseColor(const QColor &color)
{
    QPalette pal = m_pCtxTableView->palette();
    pal.setColor(QPalette::AlternateBase, color);
    m_pCtxTableView->setPalette(pal);
}

/*!
   \brief 根据传入的 \a hashLvlToData 重置日志配置
 */
void LogWidget::onInitLogItemData(const QHash<int, LogItemData> &hashLvlToData)
{
    m_pModel->resetLogItemData(hashLvlToData);
}

/*!
   \brief 拷贝选中的数据
 */
void LogWidget::onCopySelect()
{
    QItemSelectionModel *pSelectModel = m_pCtxTableView->selectionModel();
    if (nullptr != pSelectModel)
    {
        // 最大允许读取2000行数据
        static const int sc_nMaxReadRow = 2000;
        bool trigMaxRow = false;
        int currentReadRow = 0;
        QString copyString;

        // 取得勾选的范围列表
        QItemSelection itemSelect = pSelectModel->selection();

        // 遍历各选取项
        for (const QItemSelectionRange &range : itemSelect)
        {
            for (int row = range.top(); row <= range.bottom(); ++row)
            {
                if (sc_nMaxReadRow <= currentReadRow)
                {
                    trigMaxRow = true;
                    break;
                }

                // 获取一行数据
                QString lineString;
                for (int col = range.left(); col <= range.right(); ++col)
                {
                    // 记录每列数据
                    lineString.append(range.model()->index(row, col).data(Qt::DisplayRole).toString());
                    lineString.append('\t');
                }

                // 记录一行数据
                copyString.append(lineString);
                copyString.append('\n');
                currentReadRow++;
            }

            if (trigMaxRow)
            {
                break;
            }
        }

        // 取得剪贴板数据
        QClipboard *pClip = qApp->clipboard();
        if (pClip && !copyString.isEmpty())
        {
            pClip->setText(copyString);
        }

        if (trigMaxRow)
        {
            QMessageBox::information(this, "拷贝过长", "超过2000行，仅拷贝前2000行数据");
        }
    }
}

/*!
   \brief 捕获 TinyLogEngine 发送的 \l{TextLogEvent}{文本日志事件}  \a e
        并自动更新至界面。
 */
void LogWidget::customEvent(QEvent *e)
{
    switch ((int)e->type())
    {
        case TextLog:
            {
                TextLogEvent *txt = static_cast<TextLogEvent *>(e);
                m_pModel->addMessage(txt->getDateTime(), txt->getLevel(), txt->getMessage());
                m_pCtxTableView->scrollToBottom();
            }
            break;
        default:
            break;
    }
}

/*!
   \brief 初始化界面布局，设置日志数据模型。
 */
void LogWidget::init()
{
    // 初始化界面布局
    m_pCtxTableView = new QTableView(this);

    QVBoxLayout *pContextLayout = new QVBoxLayout(this);
    pContextLayout->setMargin(0);
    pContextLayout->addWidget(m_pCtxTableView);

    QWidget *pWidget = new QWidget(this);
    //pGroupBox->setTitle(QStringLiteral("日志"));
    pWidget->setLayout(pContextLayout);
    /*
    QGroupBox *pGroupBox = new QGroupBox(this);
    pGroupBox->setTitle(QStringLiteral("日志"));
    pGroupBox->setLayout(pContextLayout);
    */

    QVBoxLayout *pMainLayout = new QVBoxLayout(this);
    pMainLayout->setMargin(0);
    pMainLayout->addWidget(pWidget);

    setLayout(pMainLayout);

    // 设置界面属性
    m_pModel = new LogModel(this);
    m_pCtxTableView->setModel(m_pModel);

    m_pCtxTableView->verticalHeader()->setVisible(false);
    m_pCtxTableView->horizontalHeader()->setStretchLastSection(true);

    // 设置默认大小
    m_pCtxTableView->horizontalHeader()->resizeSection(LogModel::DateTime, 200);
    m_pCtxTableView->horizontalHeader()->resizeSection(LogModel::Level, 100);

    // 设置间隔显示
    m_pCtxTableView->setAlternatingRowColors(false);
    m_pCtxTableView->setWordWrap(true);
    m_pCtxTableView->setTextElideMode(Qt::ElideMiddle);
    m_pCtxTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_pCtxTableView->setSelectionMode(QAbstractItemView::SingleSelection);

    // 配置动作项
    setContextMenuPolicy(Qt::ActionsContextMenu);
    m_pClearAction = new QAction("清空(&l)", this);
    m_pClearAction->setShortcut(QKeySequence(tr("Ctrl+l")));
    connect(m_pClearAction, SIGNAL(triggered()), m_pModel, SLOT(clear()));
    addAction(m_pClearAction);

    m_pCopyAction = new QAction("复制(&c)", this);
    m_pCopyAction->setShortcut(QKeySequence(tr("Ctrl+c")));
    connect(m_pCopyAction, SIGNAL(triggered()), this, SLOT(onCopySelect()));
    addAction(m_pCopyAction);
}
