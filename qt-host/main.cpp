#include <QApplication>
#include <QCoreApplication>
#include <QDirIterator>
#include <QKeyEvent>
#include <QMessageBox>
#include <QQmlComponent>
#include <QUrl>
#include <QAbstractListModel>
#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QQuickItem>
#include <QQuickWidget>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickStyle>
#include <QPushButton>\n#include <QShortcut>\n#include <QKeySequence>
#include <QScreen>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QVariantMap>
#include <QTextStream>

class PreviewListModel final : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString lastUser READ lastUser CONSTANT)
    Q_PROPERTY(int lastIndex READ lastIndex CONSTANT)\n    Q_PROPERTY(int count READ count CONSTANT)
public:
    enum Roles { NameRole = Qt::UserRole + 1, RealNameRole, IconRole, HomeDirRole, FileRole };
    explicit PreviewListModel(bool sessions, QObject *parent=nullptr) : QAbstractListModel(parent), m_sessions(sessions) {}
    int rowCount(const QModelIndex &parent = QModelIndex()) const override { Q_UNUSED(parent); return 1; }
    Q_INVOKABLE int rowCountForQml() const { return 1; }
    Q_INVOKABLE int index(int row, int column=0) const { Q_UNUSED(column); return row; }\n    Q_INVOKABLE QVariant data(int row, int role) const { const auto v=get(row); if(role==Qt::UserRole+1)return v.value("name"); if(role==Qt::UserRole+2)return v.value("realName"); return {}; }\n    Q_INVOKABLE QVariantMap get(int row) const {
        if (row != 0) return {};
        if (m_sessions) return {{ "name", "Windows" }, { "file", "windows" }};
        const QString user = qEnvironmentVariable("USERNAME", "Windows user");
        return {{ "name", user }, { "realName", user }, { "icon", "" }, { "homeDir", QDir::homePath() }};
    }
    QVariant data(const QModelIndex &index, int role) const override {
        if (!index.isValid() || index.row()!=0) return {};
        const auto v=get(0);
        switch(role) {
        case NameRole: return v.value("name");
        case RealNameRole: return v.value("realName");
        case IconRole: return v.value("icon");
        case HomeDirRole: return v.value("homeDir");
        case FileRole: return v.value("file");
        default: return {};
        }
    }
    QHash<int,QByteArray> roleNames() const override {
        return {{NameRole,"name"},{RealNameRole,"realName"},{IconRole,"icon"},{HomeDirRole,"homeDir"},{FileRole,"file"}};
    }
    QString lastUser() const { return qEnvironmentVariable("USERNAME", "Windows user"); }
    int lastIndex() const { return 0; }
private:
    bool m_sessions;
};

class PreviewKeyboard final : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool numLock READ numLock CONSTANT)
    Q_PROPERTY(bool capsLock READ capsLock CONSTANT)
public: using QObject::QObject; bool numLock() const { return false; } bool capsLock() const { return false; }
};

class PreviewSddm final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString hostName READ hostName CONSTANT)
public:
    using QObject::QObject;
    QString hostName() const { return QStringLiteral("Windows preview"); }
    Q_INVOKABLE void login(const QString &, const QString &, int) { /* Read-only preview: credentials are deliberately ignored. */ }
    Q_INVOKABLE void reboot() {}
    Q_INVOKABLE void powerOff() {}
    Q_INVOKABLE void suspend() {}
signals:
    void loginFailed();
    void loginSucceeded();
};

static QVariantMap readThemeConfig(const QString &fileName) {
    QVariantMap result;
    QFile f(fileName);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return result;
    const auto lines = QString::fromUtf8(f.readAll()).split('\n');
    for (QString line : lines) {
        line=line.trimmed();
        if (line.isEmpty() || line.startsWith('#') || line.startsWith('[')) continue;
        const qsizetype eq=line.indexOf('=');
        if (eq>0) result.insert(line.left(eq).trimmed(),line.mid(eq+1).trimmed());
    }
    return result;
}

static void exposePreviewContext(QQmlContext *ctx, PreviewListModel *users, PreviewListModel *sessions,
                                 PreviewKeyboard *keyboard, PreviewSddm *sddm, const QVariantMap &config) {
    ctx->setContextProperty("userModel", users);
    ctx->setContextProperty("sessionModel", sessions);
    ctx->setContextProperty("keyboard", keyboard);
    ctx->setContextProperty("sddm", sddm);
    ctx->setContextProperty("config", config);
}

static int validateThemes(QQmlEngine &engine, const QString &themesRoot) {
    QDir root(themesRoot);
    const auto files=root.entryInfoList(QDir::Dirs|QDir::NoDotAndDotDot);
    int checked=0, failed=0;
    QTextStream out(stdout), err(stderr);
    for (const QFileInfo &folder : files) {
        QDirIterator it(folder.absoluteFilePath(), {"Main.qml"}, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString qml=it.next();
            QQmlComponent component(&engine, QUrl::fromLocalFile(qml));
            if (component.status()==QQmlComponent::Error) {
                ++failed; err << "[QML ERROR] " << qml << "\n";
                for (const auto &e : component.errors()) err << "  " << e.toString() << "\n";
            } else {
                ++checked; out << "[QML OK] " << qml << "\n";
            }
        }
    }
    out << "QML validation: " << checked << " compiled, " << failed << " failed.\n";
    return failed==0 && checked>0 ? 0 : 2;
}

class PreviewWindow final : public QWidget {
    Q_OBJECT
public:
    explicit PreviewWindow(const QString &themeDir) {
        setWindowTitle("Qylock • Live theme preview");
        setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
        setStyleSheet("QWidget{background:#10131b;color:#f4f6fc;} QLabel{color:#f4f6fc;} QPushButton{background:#536bc1;border:0;border-radius:6px;padding:8px 14px;color:white;font-weight:600;}");
        auto *layout=new QVBoxLayout(this); layout->setContentsMargins(0,0,0,0); layout->setSpacing(0);
        auto *bar=new QFrame(this); bar->setStyleSheet("QFrame{background:rgba(12,16,26,235);border-bottom:1px solid #39445b;}");
        auto *barLayout=new QHBoxLayout(bar); barLayout->setContentsMargins(18,9,18,9);
        auto *label=new QLabel("PREVIEW ONLY  •  Windows handles sign-in and authentication  •  Keyboard input is disabled",bar);
        label->setStyleSheet("color:#dbe3f8;font-size:12px;");
        auto *close=new QPushButton("Exit preview  (Esc)",bar);
        barLayout->addWidget(label,1); barLayout->addWidget(close);
        layout->addWidget(bar);
        m_view=new QQuickWidget(this);
        m_view->setResizeMode(QQuickWidget::SizeRootObjectToView);
        m_view->setFocusPolicy(Qt::NoFocus);
        m_view->engine()->addImportPath(QCoreApplication::applicationDirPath()+"/qml");
        m_view->engine()->addImportPath(QCoreApplication::applicationDirPath()+"/qml/SddmComponents");
        auto *users=new PreviewListModel(false,this);
        auto *sessions=new PreviewListModel(true,this);
        auto *keyboard=new PreviewKeyboard(this);
        auto *sddm=new PreviewSddm(this);
        exposePreviewContext(m_view->rootContext(),users,sessions,keyboard,sddm,readThemeConfig(themeDir+"/theme.conf"));
        m_view->setSource(QUrl::fromLocalFile(themeDir+"/Main.qml"));
        layout->addWidget(m_view,1);
        connect(close,&QPushButton::clicked,this,&QWidget::close);\n        auto *escape=new QShortcut(QKeySequence(Qt::Key_Escape),this);\n        connect(escape,&QShortcut::activated,this,&QWidget::close);
        connect(m_view,&QQuickWidget::statusChanged,this,[this](QQuickWidget::Status status){
            if(status==QQuickWidget::Ready) {
                if(auto *root=m_view->rootObject()) { root->setEnabled(false); root->setFocus(false); }
                m_view->setFocusPolicy(Qt::NoFocus);
            } else if(status==QQuickWidget::Error) {
                QStringList errors; for(const auto &e:m_view->errors()) errors<<e.toString();
                QMessageBox::critical(this,"Theme could not load",errors.join("\n"));
            }
        });
        QTimer::singleShot(0,this,[this]{
            showFullScreen();
            if(auto *root=m_view->rootObject()) { root->setEnabled(false); root->setFocus(false); }
            m_view->setFocusPolicy(Qt::NoFocus);
        });
    }
protected:
    void keyPressEvent(QKeyEvent *event) override {
        if(event->key()==Qt::Key_Escape) { close(); return; }
        QWidget::keyPressEvent(event);
    }
private:
    QQuickWidget *m_view{};
};

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QCoreApplication::setApplicationName("Qylock Theme Host");
    QQuickStyle::setStyle("Basic");
    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption validate({"validate-all"},"Compile all theme QML files.","themes-directory");
    parser.addOption(validate);
    parser.addPositionalArgument("theme-directory","Directory containing the selected theme's Main.qml.");
    parser.process(app);
    QQmlEngine engine;
    engine.addImportPath(QCoreApplication::applicationDirPath()+"/qml");
    engine.addImportPath(QCoreApplication::applicationDirPath()+"/qml/SddmComponents");
    if(parser.isSet(validate)) return validateThemes(engine,parser.value(validate));
    const auto args=parser.positionalArguments();
    if(args.isEmpty() || !QFileInfo::exists(args.first()+"/Main.qml")) {
        QTextStream(stderr)<<"Usage: Qylock.ThemeHost.exe <theme-directory> | --validate-all <themes-directory>\n";
        return 2;
    }
    PreviewWindow window(QDir(args.first()).absolutePath());
    return app.exec();
}

#include "main.moc"
