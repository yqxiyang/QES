#include "LogHistoryWidget.h"
#include "ui_LogHistoryWidget.h"

#include <QFileInfo>
#include <QMessageBox>
#include <QFileSystemModel>

#include "LogFileModel.h"
#include "LogFileFilterModel.h"

#include "TinyLog.h"

//static const QString sc_strFileRootPath = "/Log";

LogHistoryWidget::LogHistoryWidget(const QString &rootPath, QWidget *parent) :
    QWidget(parent),
    ui(new Ui::LogHistoryWidget),
    m_strRootPath(rootPath)
{
    ui->setupUi(this);
    init();
}

LogHistoryWidget::~LogHistoryWidget(void)
{
    delete ui;
}

/*!
   \brief 设置文件目录根节点为 \a rootPath
 */
void LogHistoryWidget::setRootPath(const QString &rootPath)
{
    m_strRootPath = rootPath;
    m_pFileModel->setRootPath(rootPath);
}

/*!
   \brief 取得文件目录根节点
 */
QString LogHistoryWidget::getRootPath(void) const
{
    return m_pFileModel->rootPath();
}

/*!
   \brief 过滤编辑完成处理
 */
void LogHistoryWidget::onQueryEditFinished(void)
{
    QString queryStr = ui->queryEdit->text();
    m_pFilterModel->setFileFilter(queryStr);
}

/*!
   \brief 初始化界面控件
 */
void LogHistoryWidget::init(void)
{
    // 设置分裂器的比例
    ui->ctxSplitter->setSizes({1 , 3});

    ui->tableSplitter->setStretchFactor(0, 1);
    ui->tableSplitter->setStretchFactor(1, 10);

    // 设置文件模型
    m_pFileModel = new QFileSystemModel(this);
    m_pFileModel->setReadOnly(true);
    // 设置根目录
    QModelIndex index = m_pFileModel->setRootPath(m_strRootPath);

    ui->fileView->setModel(m_pFileModel);
    ui->fileView->setRootIndex(index);
    // 设置允许排序
    ui->fileView->setSortingEnabled(true);
    // 设置文件名列匹配列宽
    ui->fileView->header()->resizeSection(0, 200);
    ui->fileView->header()->setSortIndicatorShown(true);
    ui->fileView->header()->setSectionsClickable(true);

    // 文件被点击时触发
    connect(ui->fileView, SIGNAL(clicked(QModelIndex)),
         this, SLOT(onFileViewClicked(QModelIndex)));

    // 设置日志模型
    m_pLogModel = new LogFileModel(this);
    m_pFilterModel = new LogFileFilterModel(m_pLogModel, this);
    ui->logTable->setModel(m_pFilterModel);

    ui->logTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    ui->logTable->horizontalHeader()->setStretchLastSection(true);
    // 日志表格被点击时展示源数据
    connect(ui->logTable, SIGNAL(clicked(QModelIndex)),
            this, SLOT(onLogTabelClicked(QModelIndex)));
    connect(ui->logTable, SIGNAL(activated(QModelIndex)),
            this, SLOT(onLogTabelClicked(QModelIndex)));
    //! \modified 20220127 添加表头名称，用于配置界面
    ui->logTable->horizontalHeader()->setObjectName("LogTableHorizontalHeader");
    ui->logTable->verticalHeader()->setObjectName("LogTableVerticalHeader");

    // 设置查询处理
    connect(ui->queryBtn, SIGNAL(clicked()),
            this, SLOT(onQueryEditFinished()));

    // 设置详细日志展示处理
    ui->showBtn->setIcon(style()->standardIcon(QStyle::SP_TitleBarShadeButton));
    connect(ui->showBtn, &QToolButton::clicked, this, [this](){
        bool isVisible = !ui->logTextBrowser->isVisible();
        ui->logTextBrowser->setVisible(isVisible);
        ui->showBtn->setIcon(style()->standardIcon(isVisible ? QStyle::SP_TitleBarShadeButton
                                                             : QStyle::SP_TitleBarUnshadeButton));
    });

    // 设置信息
    ui->infoBtn->setIcon(style()->standardIcon(QStyle::SP_TitleBarContextHelpButton));
    connect(ui->infoBtn, SIGNAL(clicked()),
            this, SLOT(onInfoBtnClicked()));
}

/*!
   \brief 文件列表中的文件被点击时处理，传入索引 \a index ，用于更新界面
 */
void LogHistoryWidget::onFileViewClicked(const QModelIndex &index)
{
    if (!m_pFileModel->isDir(index))
    {
        if (m_CurIndex == index)
        {
            return;
        }
        m_CurIndex = index;

        // 调整界面
        // ui->queryEdit->clear();

        // 清空过滤
        m_pFilterModel->setFileFilter(QString::null);
        // 文件路径
        QString strFilePath = m_pFileModel->filePath(index);
        // 取得文件类别
        QString strCategory = getFileCategory(strFilePath);

        // 取得类型对应的匹配字串
        QString pattern;
#if 0
        // 取得文件信息存储
        QHash<QString, LogFileInfo> hashFileInfo = ConfigureReader::getInstance()->getLogFileInfo();
        if (hashFileInfo.contains(strCategory))
        {
            const LogFileInfo &fileInfo = hashFileInfo[strCategory];
            pattern = fileInfo.strPattern;
        }
        else
        {
            pattern = LogImpl::DefaultPattern;
        }
#endif

        if (strCategory == TL::DefaultCategory)
        {
            pattern = "%{date}%{level}%{info}";
        }
        else if (strCategory == TL::NetworkCategory)
        {
            pattern = "%{date}%{info}%{data}";
        }

        // 设置日志模型数据
        m_pLogModel->getFileHelper()->setPatternAndFile(pattern, strFilePath);
    }
}

/*!
   \brief 当日志表格被点击时，根据点击的 \a index 获取所在行的源数据
 */
void LogHistoryWidget::onLogTabelClicked(const QModelIndex &index)
{
    if (index.isValid())
    {
        // 取得源数据
        QString strRaw = m_pFilterModel->data(index, LogFileModel::eRawStringRole).toString().trimmed();
        ui->logTextBrowser->setText(strRaw);
    }
}

/*!
   \brief 信息按键被点击时触发
 */
void LogHistoryWidget::onInfoBtnClicked(void)
{
    QString strInfo = QStringLiteral("正则表达式语法: \n"
                                     "\n"
                                     "a|b		 匹配 a 或 b\n"
                                     "gr(a|e)y		 匹配 gray 或 grey\n"
                                     ".		 匹配任一字符\n"
                                     "[abc]		 匹配任一字符: a 或 b 或 c\n"
                                     "[^abc]		 匹配任一字符, 但不包括 a、b、c\n"
                                     "[a-z]		 匹配从 a 到 z 之间的任一字符\n"
                                     "[a-zA-Z]		 匹配从 a 到 z, 及从 A 到 Z 之间的任一字符\n"
                                     "^		 匹配文件名的头部\n"
                                     "$		 匹配文件名的尾部\n"
                                     "*		 匹配前一项内容 0 或多次\n"
                                     "?		 匹配前一项内容 0 或 1 次\n"
                                     "+		 匹配前一项内容 1 或多次\n"
                                     "{x}		 匹配前一项内容 x 次\n"
                                     "{x,}		 匹配前一项内容 x 或多次\n"
                                     "{x,y}		 匹配前一项内容次数介于 x 和 y 之间\n");
    QMessageBox::information(this, "正则表达式语法", strInfo);
}

/*!
   \brief 根据文件路径 \a filePath 取得文件类型
 */
QString LogHistoryWidget::getFileCategory(const QString &filePath)
{
    QFileInfo fileInfo(filePath);
    if (fileInfo.suffix() == "log")
    {
        return TL::DefaultCategory;
    }
    else
    {
        return TL::NetworkCategory;
    }

#if 0
    // 文件名格式 Date_Category_Num.log Num可能不存在
    QString baseName = fileInfo.baseName();
    // 按格式进行分割
    QStringList lstSplit = baseName.split('_');

    // 文件名至少包括 Date Category
    static const int sc_nMinFileNameFieldCount = 2;
    if (lstSplit.size() < sc_nMinFileNameFieldCount)
    {
        return QString();
    }

    // 判断最后的尾字符是否为数字
    QRegExp reg("\\d*");
    bool haveNum = reg.exactMatch(lstSplit.last());

    // 返回对应位置的分类名
    return haveNum ? lstSplit.at(lstSplit.size() - 2) : lstSplit.last();
#endif
}
