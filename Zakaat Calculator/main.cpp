#include <QApplication>
#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QCheckBox>
#include <QRadioButton>
#include <QDoubleSpinBox>
#include <QTextEdit>
#include <QScrollArea>
#include <QStackedWidget>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QFileDialog>
#include <QGraphicsDropShadowEffect>
#include <QFontMetrics>
#include <QPainter>
#include <QPixmap>
#include <QPolygonF>
#include <QPainterPath>
#include <QDir>
#include <QDate>
#include <QLocale>
#include <QTimer>
#include <QWheelEvent>
#include <QFocusEvent>
#include <QStringList>
#include <QFrame>

#include <fstream>
#include <iomanip>
#include <string>

// Zakaat Calculator - beginner-friendly Qt Widgets project
// The calculation logic is kept in ordinary functions, separate from the GUI.

const int ASSET_COUNT = 8;
const double ZAKAAT_RATE = 0.025;
const double GOLD_NISAB_GRAMS = 87.48;
const double SILVER_NISAB_GRAMS = 612.36;

struct ZakaatResult {
    double cash = 0;
    double bank = 0;
    double goldValue = 0;
    double silverValue = 0;
    double inventory = 0;
    double investments = 0;
    double receivables = 0;
    double otherWealth = 0;
    double totalAssets = 0;
    double liabilities = 0;
    double netWealth = 0;
    double nisabValue = 0;
    double zakaatPayable = 0;
    bool eligible = false;
    QString nisabName;
};

// Recursion: adds the asset values one by one.
double sumRecursive(const double values[], int size) {
    if (size <= 0)
        return 0;
    return values[size - 1] + sumRecursive(values, size - 1);
}

ZakaatResult calculateZakaat(const double assets[], double liabilities,
                            double goldPrice, double silverPrice,
                            bool useGoldNisab, bool lunarYearCompleted) {
    ZakaatResult result;

    result.cash = assets[0];
    result.bank = assets[1];
    result.goldValue = assets[2] * goldPrice;
    result.silverValue = assets[3] * silverPrice;
    result.inventory = assets[4];
    result.investments = assets[5];
    result.receivables = assets[6];
    result.otherWealth = assets[7];

    // Use an array and recursion to calculate total zakatable assets.
    double values[ASSET_COUNT] = {
        result.cash, result.bank, result.goldValue, result.silverValue,
        result.inventory, result.investments, result.receivables,
        result.otherWealth
    };

    result.totalAssets = sumRecursive(values, ASSET_COUNT);
    result.liabilities = liabilities;
    result.netWealth = result.totalAssets - result.liabilities;

    if (result.netWealth < 0)
        result.netWealth = 0;

    if (useGoldNisab) {
        result.nisabName = "Gold";
        result.nisabValue = GOLD_NISAB_GRAMS * goldPrice;
    } else {
        result.nisabName = "Silver";
        result.nisabValue = SILVER_NISAB_GRAMS * silverPrice;
    }

    // Zakat is calculated only when Nisab is reached and one lunar year is complete.
    if (lunarYearCompleted && result.netWealth >= result.nisabValue
        && result.nisabValue > 0) {
        result.eligible = true;
        result.zakaatPayable = result.netWealth * ZAKAAT_RATE;
    }

    return result;
}

QString makeReport(const QString &personName, const QString &currency,
                   const ZakaatResult &r, bool lunarYearCompleted) {
    QString report;
    report += "ZAKAAT CALCULATION REPORT\n";
    report += "Date: " + QDate::currentDate().toString("dd MMMM yyyy") + "\n";
    report += "Name: " + personName + "\n";
    report += "Currency: " + currency + "\n\n";

    report += "ASSET BREAKDOWN\n";
    report += "Cash: " + currency + " " + QString::number(r.cash, 'f', 2) + "\n";
    report += "Bank balance: " + currency + " " + QString::number(r.bank, 'f', 2) + "\n";
    report += "Gold value: " + currency + " " + QString::number(r.goldValue, 'f', 2) + "\n";
    report += "Silver value: " + currency + " " + QString::number(r.silverValue, 'f', 2) + "\n";
    report += "Business inventory: " + currency + " " + QString::number(r.inventory, 'f', 2) + "\n";
    report += "Investments: " + currency + " " + QString::number(r.investments, 'f', 2) + "\n";
    report += "Money owed to you: " + currency + " " + QString::number(r.receivables, 'f', 2) + "\n";
    report += "Other eligible wealth/income: " + currency + " " + QString::number(r.otherWealth, 'f', 2) + "\n\n";

    report += "Total assets: " + currency + " " + QString::number(r.totalAssets, 'f', 2) + "\n";
    report += "Liabilities deducted: " + currency + " " + QString::number(r.liabilities, 'f', 2) + "\n";
    report += "Net wealth: " + currency + " " + QString::number(r.netWealth, 'f', 2) + "\n";
    report += "Nisab selected: " + r.nisabName + "\n";
    report += "Nisab threshold: " + currency + " " + QString::number(r.nisabValue, 'f', 2) + "\n";
    report += "Lunar year completed: " + QString(lunarYearCompleted ? "Yes" : "No") + "\n\n";

    if (r.eligible) {
        report += "Zakat rate: 2.5%\n";
        report += "ZAKAT PAYABLE: " + currency + " "
               + QString::number(r.zakaatPayable, 'f', 2) + "\n";
    } else {
        report += "ZAKAT PAYABLE: 0.00\n";
        if (!lunarYearCompleted)
            report += "Reason: The one-lunar-year condition has not been confirmed.\n";
        else
            report += "Reason: Net wealth is below the selected Nisab threshold.\n";
    }

    report += "\nNote: This is an educational calculator. Confirm asset treatment, "
              "deductible debts and current Nisab rulings with a qualified scholar.\n";
    return report;
}

// ---------------------------------------------------------------------------
//  GUI helpers
// ---------------------------------------------------------------------------

// Money formatting: 6250 -> "6,250", 6250.5 -> "6,250.50"
QString formatMoney(double value) {
    QString s = QLocale(QLocale::English).toString(value, 'f', 2);
    if (s.endsWith(".00"))
        s.chop(3);
    return s;
}

// A taller, narrower number box. Figures are right-aligned, grouped with
// commas ("1,250,000") and the whole text is selected when the box is focused.
class NumberBox : public QDoubleSpinBox {
public:
    NumberBox(double maxValue, double step, int boxWidth = 160, QWidget *parent = nullptr)
        : QDoubleSpinBox(parent) {
        setLocale(QLocale(QLocale::English));
        setGroupSeparatorShown(true);
        setDecimals(2);
        setRange(0, maxValue);
        setSingleStep(step);
        setAccelerated(true);
        setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        setFocusPolicy(Qt::StrongFocus);
        setFixedSize(boxWidth, 44);              // narrow + tall
    }

    QString textFromValue(double value) const override {
        return formatMoney(value);
    }

protected:
    void focusInEvent(QFocusEvent *event) override {
        QDoubleSpinBox::focusInEvent(event);
        QTimer::singleShot(0, lineEdit(), &QLineEdit::selectAll);
    }

    // Do not change a value by accident while scrolling the page.
    void wheelEvent(QWheelEvent *event) override {
        if (hasFocus())
            QDoubleSpinBox::wheelEvent(event);
        else
            event->ignore();
    }
};

// Small PNG icons (spin-box arrows, combo arrow, check mark) drawn at start-up
// so that the style sheet can refer to them without extra resource files.
QString makeIcon(const QString &name) {
    QString path = QDir::temp().filePath("zakat_" + name + ".png");
    QPixmap pm(20, 20);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);

    if (name == "check") {
        QPen pen(QColor("#FFFFFF"), 2.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(pen);
        p.drawPolyline(QPolygonF() << QPointF(5, 10.5) << QPointF(8.5, 14) << QPointF(15, 6.5));
    } else {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#4F7A4B"));
        QPolygonF tri;
        if (name == "up")
            tri << QPointF(4.5, 13) << QPointF(15.5, 13) << QPointF(10, 6.5);
        else
            tri << QPointF(4.5, 7) << QPointF(15.5, 7) << QPointF(10, 13.5);
        p.drawPolygon(tri);
    }
    p.end();
    pm.save(path);
    return path;
}

QString buildStyleSheet() {
    QString css = QStringLiteral(R"CSS(
QWidget { font-family:'Segoe UI','Helvetica Neue',Arial,sans-serif; font-size:14px; color:#2E4B2F; }
QLabel { background:transparent; }

/* ---------- page + sidebar : cream is the primary colour ---------- */
QWidget#root { background:qlineargradient(x1:0,y1:0,x2:1,y2:1, stop:0 #FBF6E3, stop:1 #F3ECCB); }
QFrame#sidebar { background:qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #F6F0D6, stop:1 #E3ECC9);
                 border-right:1px solid #DDD6AE; }
QLabel#moon { font-size:44px; color:#8DB57A; }
QLabel#appTitle { font-family:Georgia,'Times New Roman',serif; font-size:30px; font-weight:700; color:#2F5D3F; }
QLabel#tagline { color:#587556; font-size:13px; }
QLabel#verse { font-family:Georgia,serif; font-style:italic; color:#6A8667; font-size:13px; }
QFrame#sideLine { background:#C9D6A9; max-height:1px; min-height:1px; }

QPushButton#navButton { text-align:left; padding:12px 16px; border:none; border-radius:11px;
                        background:transparent; font-family:Georgia,serif; font-size:16px; color:#3E5B3C; }
QPushButton#navButton:hover { background:#E6EDC9; }
QPushButton#navButton:checked { background:#3F6B45; color:#FBF6E4; }

/* ---------- cards ---------- */
QScrollArea { border:none; background:transparent; }
QWidget#scrollBody { background:transparent; }
QFrame#card { background:#FEFBEF; border:1px solid #E2DAB2; border-radius:14px; }
QLabel#cardTitle { font-family:Georgia,'Times New Roman',serif; font-size:19px; font-weight:700; color:#2F4A2C; }
QLabel#fieldLabel { color:#3B573A; font-size:14px; }
QLabel#pageTitle { font-family:Georgia,serif; font-size:28px; font-weight:700; color:#2F5D3F; }
QLabel#bodyText { font-size:15px; color:#3B573A; }
QLabel#formulaBox { background:#E6EFD0; border:1px solid #BFD6A3; border-radius:12px; padding:16px;
                    font-family:Georgia,serif; font-size:17px; font-weight:700; color:#2F5D3F; }
QLabel#arabicText { font-family:'Amiri','Scheherazade New','Traditional Arabic','Segoe UI',serif;
                    font-size:30px; color:#1F4630; background:#F6F1D9; border-radius:12px; padding:14px 18px; }
QLabel#urduText { font-family:'Noto Nastaliq Urdu','Jameel Noori Nastaleeq','Segoe UI',serif;
                  font-size:19px; color:#2E4B2F; padding:4px 2px; }
QLabel#verseRef { font-size:13px; font-style:italic; color:#6A8667; }

/* ---------- inputs ---------- */
QLineEdit { background:#FFFEF7; border:1px solid #D6CFA4; border-radius:9px; padding:0 12px;
            min-height:44px; font-size:15px; color:#2B4A2C; selection-background-color:#BFD9A8; }
QLineEdit:focus { border:2px solid #8DB57A; }

QDoubleSpinBox { background:#FFFEF7; border:1px solid #D6CFA4; border-radius:9px; padding:0 4px 0 8px;
                 min-height:42px; font-size:16px; font-weight:600; color:#2B4A2C;
                 selection-background-color:#BFD9A8; selection-color:#1F3A22; }
QDoubleSpinBox:focus { border:2px solid #8DB57A; background:#FFFFFB; }
QDoubleSpinBox::up-button   { subcontrol-origin:border; subcontrol-position:top right;
                              width:24px; margin:3px 3px 0 0; border:none; background:transparent; }
QDoubleSpinBox::down-button { subcontrol-origin:border; subcontrol-position:bottom right;
                              width:24px; margin:0 3px 3px 0; border:none; background:transparent; }
QDoubleSpinBox::up-button:hover, QDoubleSpinBox::down-button:hover { background:#E3EDCB; border-radius:5px; }
QDoubleSpinBox::up-arrow   { image:url(%UP%);   width:12px; height:12px; }
QDoubleSpinBox::down-arrow { image:url(%DOWN%); width:12px; height:12px; }

QComboBox { background:#FFFEF7; border:1px solid #D6CFA4; border-radius:9px; padding:0 12px;
            min-height:44px; font-size:15px; font-weight:600; color:#2B4A2C; }
QComboBox:focus, QComboBox:on { border:2px solid #8DB57A; }
QComboBox::drop-down { border:none; width:28px; }
QComboBox::down-arrow { image:url(%DOWN%); width:12px; height:12px; }
QComboBox QAbstractItemView { background:#FFFEF7; border:1px solid #D6CFA4; color:#2B4A2C;
                              selection-background-color:#CFE3B8; selection-color:#1F3A22; outline:0; }

/* ---------- nisab choice ---------- */
QRadioButton#nisabOption { background:#F7F2DA; border:1px solid #DDD5AC; border-radius:12px;
                           padding:8px 14px; font-size:15px; font-weight:600; spacing:12px; }
QRadioButton#nisabOption:hover { background:#F1F1D2; }
QRadioButton#nisabOption:checked { background:#DDEBC7; border:2px solid #7FAE6B; }
QRadioButton::indicator { width:18px; height:18px; border-radius:10px; border:2px solid #7FAE6B; background:#FFFEF7; }
QRadioButton::indicator:checked { background:qradialgradient(cx:.5,cy:.5,radius:.5,fx:.5,fy:.5,
                                  stop:0 #2F5D3F, stop:.5 #2F5D3F, stop:.56 #FFFEF7, stop:1 #FFFEF7); }
QCheckBox { spacing:10px; font-size:14px; }
QCheckBox::indicator { width:20px; height:20px; border:2px solid #8DB57A; border-radius:6px; background:#FFFEF7; }
QCheckBox::indicator:checked { background:#4F8A4F; border-color:#4F8A4F; image:url(%CHECK%); }

/* ---------- RESULT PANEL : deep green + gold so it stands out on cream ---------- */
QFrame#resultPanel { background:qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #3E7A4D, stop:1 #1F4630);
                     border:3px solid #D8BA5C; border-radius:22px; }
QLabel#resultTitle { font-family:Georgia,'Times New Roman',serif; font-size:30px; font-weight:700; color:#FFF6D6; }
QLabel#resultSub { font-family:Georgia,serif; font-size:17px; color:#DDEBC6; }
QFrame#amountBox { background:qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #FFFCEC, stop:1 #F2E8B9);
                   border:3px solid #D8BA5C; border-radius:16px; }
QLabel#amountLabel { font-family:Georgia,'Times New Roman',serif; font-weight:700; color:#1F4630; }
QFrame#divider { background:rgba(255,246,214,70); min-height:1px; max-height:1px; }
QLabel#breakPill { background:#F2E8B9; color:#1F4630; font-family:Georgia,serif; font-size:15px;
                   font-weight:700; border-radius:13px; padding:4px 22px; }
QLabel#resultNote { color:#C5D8B2; font-size:12px; font-style:italic; }
QLabel#breakKey { color:#E3EDD0; font-size:15px; }
QLabel#breakVal { color:#FFF6D6; font-size:15px; font-weight:700; }
QLabel#breakKeyBig { color:#FFF6D6; font-size:16px; font-weight:700; }
QLabel#breakValBig { color:#FFE98F; font-size:16px; font-weight:800; }

QPushButton#saveBtn { background:qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #5E9A58, stop:1 #3F6B45);
                      color:#FFF6D6; border:2px solid #D8BA5C; border-radius:12px; padding:13px 10px;
                      font-size:15px; font-weight:700; }
QPushButton#saveBtn:hover { background:#4F8A4F; }
QPushButton#resetBtn { background:#FEFBEF; color:#2F5D3F; border:2px solid #8DB57A; border-radius:12px;
                       padding:13px 10px; font-size:15px; font-weight:700; }
QPushButton#resetBtn:hover { background:#E6EFD0; }
QPushButton#smallBtn { background:#3F6B45; color:#FFF6D6; border:none; border-radius:10px; padding:10px 20px;
                       font-size:14px; font-weight:700; }
QPushButton#smallBtn:hover { background:#4F8A4F; }

QTextEdit { background:#FFFEF7; border:1px solid #D6CFA4; border-radius:10px; padding:10px; font-size:14px; }

QMessageBox { background:#FBF6E3; }
QMessageBox QPushButton { background:#3F6B45; color:#FFF6D6; border:none; border-radius:8px;
                          padding:8px 22px; min-width:70px; font-weight:600; }
)CSS");
    css.replace("%UP%", makeIcon("up"));
    css.replace("%DOWN%", makeIcon("down"));
    css.replace("%CHECK%", makeIcon("check"));
    return css;
}

// ---------------------------------------------------------------------------
//  Main window
// ---------------------------------------------------------------------------

class ZakaatWindow : public QWidget {
public:
    ZakaatWindow(QWidget *parent = nullptr) : QWidget(parent) {
        setObjectName("root");
        setWindowTitle("Zakat Calculator");
        setMinimumSize(1180, 740);
        resize(1300, 840);

        QHBoxLayout *rootLayout = new QHBoxLayout(this);
        rootLayout->setContentsMargins(0, 0, 0, 0);
        rootLayout->setSpacing(0);

        rootLayout->addWidget(buildSidebar());

        pages = new QStackedWidget;
        pages->addWidget(buildCalculatorPage());
        pages->addWidget(buildHistoryPage());
        pages->addWidget(buildAboutPage());
        pages->addWidget(buildSettingsPage());
        rootLayout->addWidget(pages, 1);

        setStyleSheet(buildStyleSheet());

        // Every input recalculates the result immediately.
        auto update = [this]() { refresh(); };
        for (int i = 0; i < ASSET_COUNT; i++)
            connect(assetFields[i], QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, update);
        connect(debtsField, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, update);
        connect(goldPriceField, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, update);
        connect(silverPriceField, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, update);
        connect(goldRadio, &QRadioButton::toggled, this, update);
        connect(lunarYearCheck, &QCheckBox::toggled, this, update);
        connect(currencyBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, update);

        connect(saveButton, &QPushButton::clicked, this, [this]() { saveReport(); });
        connect(resetButton, &QPushButton::clicked, this, [this]() { clearForm(); });

        refresh();
    }

private:
    QStackedWidget *pages;
    QLineEdit *nameField;
    NumberBox *assetFields[ASSET_COUNT];
    NumberBox *goldPriceField;
    NumberBox *silverPriceField;
    NumberBox *debtsField;
    QComboBox *currencyBox;
    QRadioButton *goldRadio;
    QRadioButton *silverRadio;
    QCheckBox *lunarYearCheck;

    QLabel *amountLabel;
    QLabel *statusLabel;
    QLabel *totalAssetsValue;
    QLabel *liabilitiesValue;
    QLabel *netWealthValue;
    QLabel *nisabKey;
    QLabel *nisabValue;
    QLabel *zakatValue;
    QPushButton *saveButton;
    QPushButton *resetButton;
    QTextEdit *historyView;

    QString latestReport;
    double latestTotalAssets = 0;
    double latestPayable = 0;

    // ----- small builders ---------------------------------------------------

    QFrame *makeCard(const QString &icon, const QString &title, QGridLayout *&grid) {
        QFrame *card = new QFrame;
        card->setObjectName("card");
        grid = new QGridLayout(card);
        grid->setContentsMargins(20, 12, 20, 14);
        grid->setHorizontalSpacing(12);
        grid->setVerticalSpacing(8);
        grid->setColumnStretch(0, 1);
        grid->setColumnStretch(3, 1);
        grid->setColumnMinimumWidth(2, 14);

        QLabel *t = new QLabel(icon + "  " + title);
        t->setObjectName("cardTitle");
        grid->addWidget(t, 0, 0, 1, 5);
        return card;
    }

    void addField(QGridLayout *grid, int row, int col, const QString &text, QWidget *field) {
        QLabel *label = new QLabel(text);
        label->setObjectName("fieldLabel");
        label->setWordWrap(true);
        label->setMinimumWidth(70);
        grid->addWidget(label, row, col, Qt::AlignVCenter);
        grid->addWidget(field, row, col + 1, Qt::AlignVCenter | Qt::AlignRight);
    }

    NumberBox *moneyBox() { return new NumberBox(9999999999.0, 100); }
    NumberBox *gramsBox() { return new NumberBox(1000000.0, 1); }
    NumberBox *priceBox() { return new NumberBox(10000000.0, 100); }

    // ----- pages ------------------------------------------------------------

    QWidget *buildSidebar() {
        QFrame *side = new QFrame;
        side->setObjectName("sidebar");
        side->setFixedWidth(230);
        QVBoxLayout *v = new QVBoxLayout(side);
        v->setContentsMargins(16, 28, 16, 24);
        v->setSpacing(6);

        QLabel *moon = new QLabel(QStringLiteral("\u262A"));
        moon->setObjectName("moon");
        moon->setAlignment(Qt::AlignCenter);
        QLabel *title = new QLabel("Zakat\nCalculator");
        title->setObjectName("appTitle");
        title->setAlignment(Qt::AlignCenter);
        QFrame *line = new QFrame;
        line->setObjectName("sideLine");
        QLabel *tagline = new QLabel("Calculate your Zakat\nwith clarity and confidence.");
        tagline->setObjectName("tagline");
        tagline->setAlignment(Qt::AlignCenter);

        v->addWidget(moon);
        v->addWidget(title);
        v->addSpacing(6);
        v->addWidget(line);
        v->addSpacing(6);
        v->addWidget(tagline);
        v->addSpacing(22);

        const QStringList names = {"Calculator", "History", "About", "Settings"};
        const QStringList icons = {
            QStringLiteral("\U0001F9EE"), QStringLiteral("\U0001F4DC"),
            QStringLiteral("\u2139"),     QStringLiteral("\u2699")
        };
        for (int i = 0; i < names.size(); i++) {
            QPushButton *b = new QPushButton(icons[i] + "   " + names[i]);
            b->setObjectName("navButton");
            b->setCheckable(true);
            b->setAutoExclusive(true);
            b->setChecked(i == 0);
            b->setCursor(Qt::PointingHandCursor);
            connect(b, &QPushButton::clicked, this, [this, i]() {
                pages->setCurrentIndex(i);
                if (i == 1)
                    loadHistory();
            });
            v->addWidget(b);
        }

        v->addStretch(1);
        QLabel *verse = new QLabel(QStringLiteral("\u201CAnd establish prayer\nand give Zakat.\u201D\n\u2014 Qur\u2019an 2:43"));
        verse->setObjectName("verse");
        verse->setAlignment(Qt::AlignCenter);
        v->addWidget(verse);
        return side;
    }

    QWidget *buildCalculatorPage() {
        QWidget *page = new QWidget;
        QHBoxLayout *h = new QHBoxLayout(page);
        h->setContentsMargins(18, 16, 22, 18);
        h->setSpacing(20);

        // ---- left: input cards (scrollable) ----
        QScrollArea *scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        QWidget *body = new QWidget;
        body->setObjectName("scrollBody");
        QVBoxLayout *cards = new QVBoxLayout(body);
        cards->setContentsMargins(4, 4, 8, 4);
        cards->setSpacing(10);
        scroll->setWidget(body);

        QGridLayout *g = nullptr;

        // Personal information
        cards->addWidget(makeCard(QStringLiteral("\U0001F464"), "Personal Information", g));
        nameField = new QLineEdit;
        nameField->setPlaceholderText("Enter your name");
        nameField->setMinimumWidth(220);
        currencyBox = new QComboBox;
        currencyBox->addItems({"PKR", "USD", "GBP", "AED"});
        currencyBox->setFixedSize(110, 44);
        addField(g, 1, 0, "Name:", nameField);
        addField(g, 1, 3, "Currency:", currencyBox);

        // Assets
        cards->addWidget(makeCard(QStringLiteral("\U0001F4B0"), "Assets (Wealth)", g));
        for (int i = 0; i < 6; i++)
            assetFields[i] = (i == 2 || i == 3) ? gramsBox() : moneyBox();
        addField(g, 1, 0, "Cash:", assetFields[0]);
        addField(g, 1, 3, "Bank Balance:", assetFields[1]);
        addField(g, 2, 0, "Gold (grams):", assetFields[2]);
        addField(g, 2, 3, "Silver (grams):", assetFields[3]);
        addField(g, 3, 0, "Inventory:", assetFields[4]);
        addField(g, 3, 3, "Investments:", assetFields[5]);

        // Other wealth & liabilities
        cards->addWidget(makeCard(QStringLiteral("\U0001F91D"), "Other Wealth & Liabilities", g));
        assetFields[6] = moneyBox();
        assetFields[7] = moneyBox();
        debtsField = moneyBox();
        addField(g, 1, 0, "Money Owed to You:", assetFields[6]);
        addField(g, 1, 3, "Short-term Debts:", debtsField);
        addField(g, 2, 0, "Eligible Income:", assetFields[7]);

        // Nisab choice
        cards->addWidget(makeCard(QStringLiteral("\u2696"), "Nisab Choice", g));
        goldRadio = new QRadioButton(QStringLiteral("Gold Based\n(87.48 g)"));
        silverRadio = new QRadioButton(QStringLiteral("Silver Based\n(612.36 g)"));
        goldRadio->setObjectName("nisabOption");
        silverRadio->setObjectName("nisabOption");
        goldRadio->setChecked(true);
        goldRadio->setCursor(Qt::PointingHandCursor);
        silverRadio->setCursor(Qt::PointingHandCursor);
        QHBoxLayout *radios = new QHBoxLayout;
        radios->setSpacing(14);
        radios->addWidget(goldRadio, 1);
        radios->addWidget(silverRadio, 1);
        g->addLayout(radios, 1, 0, 1, 5);
        lunarYearCheck = new QCheckBox("I confirm my wealth has stayed at or above Nisab for one lunar year.");
        g->addWidget(lunarYearCheck, 2, 0, 1, 5);

        // Market prices
        cards->addWidget(makeCard(QStringLiteral("\U0001F4C8"), "Market Prices (Editable)", g));
        goldPriceField = priceBox();
        silverPriceField = priceBox();
        addField(g, 1, 0, "Gold Price (per gram):", goldPriceField);
        addField(g, 1, 3, "Silver Price (per gram):", silverPriceField);
        cards->addStretch(1);

        h->addWidget(scroll, 1);

        // ---- right: result panel + buttons ----
        QVBoxLayout *right = new QVBoxLayout;
        right->setSpacing(16);
        right->addWidget(buildResultPanel(), 1);

        QHBoxLayout *buttons = new QHBoxLayout;
        buttons->setSpacing(12);
        saveButton = new QPushButton(QStringLiteral("\U0001F4C4  Save Report"));
        saveButton->setObjectName("saveBtn");
        resetButton = new QPushButton(QStringLiteral("\u21BA  Reset"));
        resetButton->setObjectName("resetBtn");
        saveButton->setCursor(Qt::PointingHandCursor);
        resetButton->setCursor(Qt::PointingHandCursor);
        buttons->addWidget(saveButton, 3);
        buttons->addWidget(resetButton, 2);
        right->addLayout(buttons);

        QWidget *rightWrap = new QWidget;
        rightWrap->setFixedWidth(364);
        rightWrap->setLayout(right);
        right->setContentsMargins(6, 4, 6, 4);   // room for the drop shadow
        h->addWidget(rightWrap);
        return page;
    }

    QWidget *buildResultPanel() {
        QFrame *panel = new QFrame;
        panel->setObjectName("resultPanel");

        // Strong shadow so the result lifts off the cream page.
        QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect(panel);
        shadow->setBlurRadius(44);
        shadow->setOffset(0, 10);
        shadow->setColor(QColor(31, 70, 48, 150));
        panel->setGraphicsEffect(shadow);

        QVBoxLayout *v = new QVBoxLayout(panel);
        v->setContentsMargins(22, 26, 22, 24);
        v->setSpacing(10);

        QLabel *title = new QLabel("Zakat Result");
        title->setObjectName("resultTitle");
        title->setAlignment(Qt::AlignCenter);
        QLabel *sub = new QLabel("Payable Zakat");
        sub->setObjectName("resultSub");
        sub->setAlignment(Qt::AlignCenter);
        v->addWidget(title);
        v->addWidget(sub);
        v->addSpacing(4);

        QFrame *amountBox = new QFrame;
        amountBox->setObjectName("amountBox");
        QVBoxLayout *av = new QVBoxLayout(amountBox);
        av->setContentsMargins(10, 18, 10, 18);
        amountLabel = new QLabel("PKR 0");
        amountLabel->setObjectName("amountLabel");
        amountLabel->setAlignment(Qt::AlignCenter);
        av->addWidget(amountLabel);
        v->addWidget(amountBox);

        statusLabel = new QLabel;
        statusLabel->setAlignment(Qt::AlignCenter);
        statusLabel->setWordWrap(true);
        statusLabel->setMinimumHeight(44);
        v->addWidget(statusLabel);

        // "Breakdown" divider
        QHBoxLayout *div = new QHBoxLayout;
        QFrame *l1 = new QFrame; l1->setObjectName("divider");
        QFrame *l2 = new QFrame; l2->setObjectName("divider");
        QLabel *pill = new QLabel("Breakdown");
        pill->setObjectName("breakPill");
        div->addWidget(l1, 1);
        div->addWidget(pill);
        div->addWidget(l2, 1);
        v->addLayout(div);
        v->addSpacing(4);

        QGridLayout *rows = new QGridLayout;
        rows->setHorizontalSpacing(10);
        rows->setVerticalSpacing(14);
        auto addRow = [&](int r, const QString &key, QLabel *&value, bool big = false) {
            QLabel *k = new QLabel(key);
            k->setObjectName(big ? "breakKeyBig" : "breakKey");
            value = new QLabel("-");
            value->setObjectName(big ? "breakValBig" : "breakVal");
            value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            rows->addWidget(k, r, 0);
            rows->addWidget(value, r, 1);
        };
        addRow(0, "Total Assets:", totalAssetsValue);
        addRow(1, "Total Liabilities:", liabilitiesValue);
        addRow(2, "Net Wealth:", netWealthValue);
        addRow(3, "Nisab (Gold):", nisabValue);
        nisabKey = qobject_cast<QLabel *>(rows->itemAtPosition(3, 0)->widget());
        addRow(4, "Zakat (2.5%):", zakatValue, true);
        rows->setColumnStretch(1, 1);
        v->addLayout(rows);
        v->addStretch(1);

        QLabel *note = new QLabel("Zakat is 2.5% of net wealth once Nisab is reached\nand one lunar year has passed.");
        note->setObjectName("resultNote");
        note->setAlignment(Qt::AlignCenter);
        v->addWidget(note);
        return panel;
    }

    QWidget *buildHistoryPage() {
        QWidget *page = new QWidget;
        QVBoxLayout *v = new QVBoxLayout(page);
        v->setContentsMargins(32, 28, 32, 28);
        v->setSpacing(14);
        QLabel *t = new QLabel("History");
        t->setObjectName("pageTitle");
        QLabel *d = new QLabel("Reports you have saved are listed here.");
        d->setObjectName("bodyText");
        historyView = new QTextEdit;
        historyView->setReadOnly(true);
        QPushButton *refreshBtn = new QPushButton("Refresh");
        refreshBtn->setObjectName("smallBtn");
        refreshBtn->setCursor(Qt::PointingHandCursor);
        connect(refreshBtn, &QPushButton::clicked, this, [this]() { loadHistory(); });
        v->addWidget(t);
        v->addWidget(d);
        v->addWidget(historyView, 1);
        v->addWidget(refreshBtn, 0, Qt::AlignLeft);
        return page;
    }

    // Adds a titled card with rich-text body to the About page and returns its layout.
    QVBoxLayout *addAboutCard(QVBoxLayout *parent, const QString &title, const QString &html = QString()) {
        QFrame *card = new QFrame;
        card->setObjectName("card");
        QVBoxLayout *cv = new QVBoxLayout(card);
        cv->setContentsMargins(22, 16, 22, 18);
        cv->setSpacing(10);
        QLabel *t = new QLabel(title);
        t->setObjectName("cardTitle");
        t->setWordWrap(true);
        cv->addWidget(t);
        if (!html.isEmpty()) {
            QLabel *b = new QLabel(html);
            b->setObjectName("bodyText");
            b->setTextFormat(Qt::RichText);
            b->setWordWrap(true);
            cv->addWidget(b);
        }
        parent->addWidget(card);
        return cv;
    }

    // One Quran verse: Arabic, English meaning, Urdu meaning, reference.
    void addVerseCard(QVBoxLayout *parent, const QString &title, const QString &arabic,
                      const QString &english, const QString &urdu, const QString &reference) {
        QVBoxLayout *cv = addAboutCard(parent, title);

        QLabel *ar = new QLabel(arabic);
        ar->setObjectName("arabicText");
        ar->setWordWrap(true);
        ar->setLayoutDirection(Qt::RightToLeft);
        ar->setAlignment(Qt::AlignLeading | Qt::AlignVCenter);
        cv->addWidget(ar);

        QLabel *en = new QLabel("<b>English meaning</b><br>" + english);
        en->setObjectName("bodyText");
        en->setTextFormat(Qt::RichText);
        en->setWordWrap(true);
        cv->addWidget(en);

        QLabel *ur = new QLabel(QString::fromUtf8("<b>اردو مفہوم</b><br>") + urdu);
        ur->setTextFormat(Qt::RichText);
        ur->setObjectName("urduText");
        ur->setWordWrap(true);
        ur->setLayoutDirection(Qt::RightToLeft);
        ur->setAlignment(Qt::AlignLeading | Qt::AlignVCenter);
        cv->addWidget(ur);

        QLabel *ref = new QLabel(reference);
        ref->setObjectName("verseRef");
        cv->addWidget(ref);
    }

    QWidget *buildAboutPage() {
        QWidget *page = new QWidget;
        QVBoxLayout *v = new QVBoxLayout(page);
        v->setContentsMargins(32, 24, 32, 10);
        v->setSpacing(8);

        QLabel *t = new QLabel("About Zakat");
        t->setObjectName("pageTitle");
        QLabel *d = new QLabel("The Islamic framework behind this calculator.");
        d->setObjectName("bodyText");
        v->addWidget(t);
        v->addWidget(d);

        QScrollArea *scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        QWidget *body = new QWidget;
        body->setObjectName("scrollBody");
        QVBoxLayout *c = new QVBoxLayout(body);
        c->setContentsMargins(2, 6, 10, 14);
        c->setSpacing(14);
        scroll->setWidget(body);
        v->addWidget(scroll, 1);

        const QString li = "<li style='margin-bottom:5px;'>";

        // 1. Meaning and purpose
        addAboutCard(c, "1.  Meaning and Purpose",
            "Zakat comes from the Arabic concept of <b>purification and growth</b>. It is an "
            "obligatory form of worship that purifies wealth and helps support people in need.");

        // 2. Conditions
        addAboutCard(c, "2.  Conditions for Zakat",
            "The general framework covers:"
            "<ul>" + li + "Being Muslim.</li>"
            + li + "Having qualifying wealth under one's ownership.</li>"
            + li + "Reaching the applicable <b>Nisab</b> threshold.</li>"
            + li + "Completion of one lunar year (<b>Hawl</b>) for wealth categories to which Hawl applies.</li>"
            + li + "Having eligible wealth after accounting for applicable deductible liabilities.</li></ul>");

        // 3. Zakatable wealth
        addAboutCard(c, "3.  Zakatable Wealth",
            "<ul>" + li + "Cash and savings.</li>"
            + li + "Gold and silver.</li>"
            + li + "Business inventory and trade goods.</li>"
            + li + "Investments and eligible shares.</li>"
            + li + "Money owed to the owner when recoverable.</li>"
            + li + "Other qualifying financial assets.</li></ul>"
            "Personal-use belongings such as ordinary clothing, furniture and a personal residence "
            "are generally excluded. <i>Some asset classifications have differences between scholars.</i>");

        // 4. Calculation
        QVBoxLayout *calc = addAboutCard(c, "4.  Calculation");
        QLabel *formula = new QLabel(QString::fromUtf8(
            "Net Zakatable Wealth  =  Eligible Assets  −  Deductible Liabilities\n"
            "Zakat  =  Net Zakatable Wealth  ×  0.025"));
        formula->setObjectName("formulaBox");
        formula->setAlignment(Qt::AlignCenter);
        formula->setWordWrap(true);
        calc->addWidget(formula);

        QLabel *nisabText = new QLabel(
            "This project uses the Nisab values specified in its proposal:"
            "<table width='100%' cellspacing='0' cellpadding='9' style='margin-top:8px;'>"
            "<tr bgcolor='#DDEBC7'><th align='left'>Standard</th><th align='left'>Quantity</th></tr>"
            "<tr bgcolor='#FFFEF7'><td>Gold</td><td>87.48 grams</td></tr>"
            "<tr bgcolor='#F6F1D9'><td>Silver</td><td>612.36 grams</td></tr>"
            "<tr bgcolor='#FFFEF7'><td>Zakat rate</td><td>2.5%</td></tr></table>"
            "<p><i>These are the project's adopted reference quantities, not a claim that every school "
            "uses identical conversions or Nisab selection.</i></p>");
        nisabText->setObjectName("bodyText");
        nisabText->setTextFormat(Qt::RichText);
        nisabText->setWordWrap(true);
        calc->addWidget(nisabText);

        // 5. Eight categories
        addAboutCard(c, "5.  The Eight Categories of Recipients",
            "Surah At-Tawbah, verse 60 (9:60) names eight categories of people who may receive Zakat:"
            "<ol>"
            + li + "<b>Al-Fuqara’ (the poor)</b> – people with little or no means of "
                   "support, who cannot meet their basic needs.</li>"
            + li + "<b>Al-Masakin (the needy)</b> – people who have some income or property but "
                   "not enough to meet their needs. Scholars differ on exactly how the two groups are distinguished.</li>"
            + li + "<b>Al-‘Amilina ‘alayha (Zakat administrators)</b> – those "
                   "appointed to collect, record and distribute Zakat, who may be paid from it for their work.</li>"
            + li + "<b>Al-Mu’allafatu qulubuhum (hearts to be reconciled)</b> – people "
                   "whose hearts are to be won or strengthened, such as new Muslims. Scholars differ on how this "
                   "category applies today.</li>"
            + li + "<b>Fir-Riqab (freeing captives)</b> – helping to free people from slavery or "
                   "captivity. Some contemporary scholars extend this to similar forms of bondage; views differ.</li>"
            + li + "<b>Al-Gharimin (those in debt)</b> – people burdened by debts taken on for "
                   "permissible needs who are unable to repay them.</li>"
            + li + "<b>Fi sabilillah (in the cause of Allah)</b> – efforts in the way of Allah. "
                   "Scholars differ on how broadly this is understood, so guidance is advisable.</li>"
            + li + "<b>Ibn as-sabil (the stranded traveller)</b> – a traveller who has run out of "
                   "funds and cannot reach home, even if wealthy there.</li>"
            "</ol>"
            "Zakat is generally not given to one's own dependants (such as spouse, children or parents "
            "who are supported by you). Please confirm particular cases with a qualified scholar.");

        // 6. Verses
        QLabel *vh = new QLabel("Quranic Verses");
        vh->setObjectName("pageTitle");
        c->addSpacing(4);
        c->addWidget(vh);

        addVerseCard(c, QString::fromUtf8("Surah Al-Baqarah · 2:43"),
            QString::fromUtf8("وَأَقِيمُوا الصَّلَاةَ وَآتُوا الزَّكَاةَ وَارْكَعُوا مَعَ الرَّاكِعِينَ"),
            "Establish prayer, give Zakat, and bow with those who bow in worship.",
            QString::fromUtf8("نماز قائم کرو، زکوٰۃ ادا کرو اور رکوع کرنے والوں کے ساتھ رکوع کرو۔"),
            "Reference: Quran 2:43");

        addVerseCard(c, QString::fromUtf8("Surah At-Tawbah · 9:103"),
            QString::fromUtf8("خُذْ مِنْ أَمْوَالِهِمْ صَدَقَةً تُطَهِّرُهُمْ وَتُزَكِّيهِم بِهَا"),
            "Take charity from their wealth through which they may be purified and elevated.",
            QString::fromUtf8("ان کے اموال میں سے صدقہ لیجیے جس کے ذریعے آپ انہیں پاک کریں اور ان کا تزکیہ فرمائیں۔"),
            "Reference: Quran 9:103");

        addVerseCard(c, QString::fromUtf8("Surah At-Tawbah · 9:60"),
            QString::fromUtf8("إِنَّمَا الصَّدَقَاتُ لِلْفُقَرَاءِ وَالْمَسَاكِينِ وَالْعَامِلِينَ عَلَيْهَا"),
            "Zakat is designated for the poor, the needy, those administering it, and the other "
            "categories specified in this verse.",
            QString::fromUtf8("صدقات فقراء، مساکین، زکوٰۃ کے منتظمین اور قرآن میں بیان کردہ دیگر مستحقین کے لیے ہیں۔"),
            "Reference: Quran 9:60");

        // Disclaimer
        addAboutCard(c, "Note",
            "This is an educational tool, not a religious ruling. Gold and silver are entered in grams "
            "and multiplied by the price per gram; enter only wealth that is not already counted in "
            "another field. Please confirm how particular assets and debts are treated with a qualified scholar.");
        c->addStretch(1);
        return page;
    }

    QWidget *buildSettingsPage() {
        QWidget *page = new QWidget;
        QVBoxLayout *v = new QVBoxLayout(page);
        v->setContentsMargins(32, 28, 32, 28);
        v->setSpacing(14);
        QLabel *t = new QLabel("Settings");
        t->setObjectName("pageTitle");
        QLabel *d = new QLabel("Gold and silver prices can be edited on the Calculator page. "
                               "Here you can remove the saved calculation history.");
        d->setObjectName("bodyText");
        d->setWordWrap(true);
        QPushButton *clearBtn = new QPushButton("Clear saved history");
        clearBtn->setObjectName("smallBtn");
        clearBtn->setCursor(Qt::PointingHandCursor);
        connect(clearBtn, &QPushButton::clicked, this, [this]() { clearHistory(); });
        v->addWidget(t);
        v->addWidget(d);
        v->addWidget(clearBtn, 0, Qt::AlignLeft);
        v->addStretch(1);
        return page;
    }

    // ----- logic ------------------------------------------------------------

    void setStatus(const QString &text, const QString &color) {
        statusLabel->setText(text);
        statusLabel->setStyleSheet("font-size:16px; font-weight:700; color:" + color + ";");
    }

    void refresh() {
        const QString cur = currencyBox->currentText();
        goldPriceField->setPrefix(cur + " ");
        silverPriceField->setPrefix(cur + " ");

        // Dynamic memory + array, as in the course outline.
        double *assetValues = new double[ASSET_COUNT];
        for (int i = 0; i < ASSET_COUNT; i++)
            assetValues[i] = assetFields[i]->value();

        const double goldPrice = goldPriceField->value();
        const double silverPrice = silverPriceField->value();
        const bool useGold = goldRadio->isChecked();
        const bool lunar = lunarYearCheck->isChecked();

        ZakaatResult r = calculateZakaat(assetValues, debtsField->value(), goldPrice,
                                         silverPrice, useGold, lunar);
        const double goldGrams = assetValues[2];
        const double silverGrams = assetValues[3];
        delete[] assetValues;

        // Result text
        totalAssetsValue->setText(cur + " " + formatMoney(r.totalAssets));
        liabilitiesValue->setText(cur + " " + formatMoney(r.liabilities));
        netWealthValue->setText(cur + " " + formatMoney(r.netWealth));
        nisabKey->setText("Nisab (" + r.nisabName + "):");
        nisabValue->setText(cur + " " + formatMoney(r.nisabValue));
        zakatValue->setText(cur + " " + formatMoney(r.zakaatPayable));

        // Big amount: shrink the font if the figure is very long.
        const QString amountText = cur + " " + formatMoney(r.zakaatPayable);
        int px = 46;
        QFont f("Georgia");
        f.setBold(true);
        for (; px > 18; px -= 2) {
            f.setPixelSize(px);
            if (QFontMetrics(f).horizontalAdvance(amountText) <= 270)
                break;
        }
        amountLabel->setText(amountText);
        amountLabel->setStyleSheet(QString("font-size:%1px;").arg(px));

        // Status line
        const double nisabPrice = useGold ? goldPrice : silverPrice;
        if (nisabPrice <= 0)
            setStatus(QString("Enter today's %1 price to check Nisab")
                          .arg(useGold ? "gold" : "silver"), "#E3EDD0");
        else if (goldGrams > 0 && goldPrice <= 0)
            setStatus("Enter the gold price to value your gold", "#F7DE8A");
        else if (silverGrams > 0 && silverPrice <= 0)
            setStatus("Enter the silver price to value your silver", "#F7DE8A");
        else if (!lunar)
            setStatus("Confirm the one-lunar-year condition to calculate Zakat", "#F7DE8A");
        else if (r.eligible)
            setStatus(QStringLiteral("\u2714  You are eligible for Zakat!"), "#C4F2A4");
        else
            setStatus("Net wealth is below Nisab \u2013 no Zakat is due", "#F7DE8A");

        latestTotalAssets = r.totalAssets;
        latestPayable = r.zakaatPayable;
        latestReport = makeReport(nameField->text().trimmed().isEmpty()
                                  ? "Not provided" : nameField->text().trimmed(),
                                  cur, r, lunar);
    }

    void saveReport() {
        refresh();   // make sure the report matches what is on screen
        if (latestTotalAssets <= 0) {
            QMessageBox::warning(this, "No Report", "Please enter your assets first.");
            return;
        }

        QString fileName = QFileDialog::getSaveFileName(
            this, "Save Zakat Report", "Zakaat_Report.txt", "Text Files (*.txt)");
        if (fileName.isEmpty())
            return;

        std::ofstream file(fileName.toStdString());
        if (!file) {
            QMessageBox::critical(this, "File Error", "Could not create the report file.");
            return;
        }

        file << latestReport.toStdString();
        file.close();

        // File handling: append a short entry to the calculation history.
        std::ofstream history("zakaat_history.txt", std::ios::app);
        if (history) {
            history << QDate::currentDate().toString("yyyy-MM-dd").toStdString()
                    << " | " << nameField->text().toStdString()
                    << " | " << currencyBox->currentText().toStdString()
                    << " " << formatMoney(latestPayable).toStdString() << "\n";
        }

        QMessageBox::information(this, "Saved", "Report saved successfully.");
    }

    void loadHistory() {
        std::ifstream file("zakaat_history.txt");
        QString text;
        std::string line;
        while (file && std::getline(file, line))
            text += QString::fromStdString(line) + "\n";
        if (text.isEmpty())
            text = "No saved calculations yet.";
        historyView->setPlainText(text);
    }

    void clearHistory() {
        if (QMessageBox::question(this, "Clear history",
                                  "Delete all saved history entries?") != QMessageBox::Yes)
            return;
        std::ofstream file("zakaat_history.txt", std::ios::trunc);
        QMessageBox::information(this, "History", "Saved history was cleared.");
    }

    void clearForm() {
        nameField->clear();
        for (int i = 0; i < ASSET_COUNT; i++)
            assetFields[i]->setValue(0);
        debtsField->setValue(0);
        goldPriceField->setValue(0);
        silverPriceField->setValue(0);
        goldRadio->setChecked(true);
        lunarYearCheck->setChecked(false);
        refresh();
    }
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    ZakaatWindow window;
    window.show();
    return app.exec();
}
