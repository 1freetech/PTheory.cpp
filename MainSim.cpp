#include <QtWidgets/QApplication>
#include <QtWidgets/QWidget>
#include <QtWidgets/QFrame>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QSpacerItem>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QPen>
#include <QtGui/QFont>
#include <QtGui/QPixmap>
#include <QtCore/QVector>
#include <QtCore/QString>
#include <QtCore/QFile>
#include <cmath>
#include <limits>

struct ChartData {
    QVector<int> years;
    QVector<double> valuesUsd;
    QString title;
    QString lineColorName;
    bool valid = false;
};

class ChartWidget : public QWidget {
public:
    explicit ChartWidget(QWidget* parent = nullptr)
        : QWidget(parent) {
        setMinimumSize(820, 620);
        setAutoFillBackground(true);
    }

    void setChartData(const ChartData& d) {
        data = d;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QColor bg("#000000");
        const QColor neon("#39ff14");
        QColor lineColor = QColor(data.lineColorName.trimmed());
        if (!lineColor.isValid()) {
            lineColor = QColor("orange");
        }

        painter.fillRect(rect(), bg);

        QRect area = rect().adjusted(72, 50, -40, -72);
        if (area.width() <= 0 || area.height() <= 0) {
            return;
        }

        painter.setPen(QPen(neon, 1));
        painter.drawRect(area);

        if (!data.valid || data.years.isEmpty() || data.valuesUsd.isEmpty()) {
            painter.setPen(neon);
            painter.setFont(QFont("Arial", 15, QFont::Bold));
            painter.drawText(rect(), Qt::AlignCenter, "Generate a chart");
            return;
        }

        double minY = std::numeric_limits<double>::max();
        double maxY = std::numeric_limits<double>::lowest();

        QVector<double> valuesMillions;
        valuesMillions.reserve(data.valuesUsd.size());

        for (double v : data.valuesUsd) {
            double vm = v / 1e6;
            valuesMillions.push_back(vm);
            if (vm < minY) minY = vm;
            if (vm > maxY) maxY = vm;
        }

        if (std::abs(maxY - minY) < 1e-12) {
            maxY += 1.0;
            minY -= 1.0;
        }

        double yPadding = (maxY - minY) * 0.10;
        minY -= yPadding;
        maxY += yPadding;

        int startYear = data.years.first();
        int endYear = data.years.last();
        int yearRange = std::max(1, endYear - startYear);

        auto mapX = [&](int year) -> double {
            return area.left() + (double)(year - startYear) / yearRange * area.width();
        };

        auto mapY = [&](double valM) -> double {
            return area.bottom() - (valM - minY) / (maxY - minY) * area.height();
        };

        painter.setFont(QFont("Arial", 10));

        for (int i = 0; i <= 5; ++i) {
            double yVal = minY + (maxY - minY) * i / 5.0;
            int py = (int)std::round(mapY(yVal));

            painter.setPen(QPen(QColor(57, 255, 20, 35), 1));
            painter.drawLine(area.left(), py, area.right(), py);

            painter.setPen(neon);
            QString label = QString::number(yVal, 'f', 2);
            painter.drawText(8, py + 4, label);
        }

        for (int year = startYear; year <= endYear; year += std::max(1, yearRange / 6)) {
            int px = (int)std::round(mapX(year));

            painter.setPen(QPen(QColor(57, 255, 20, 35), 1));
            painter.drawLine(px, area.top(), px, area.bottom());

            painter.setPen(neon);
            painter.drawText(px - 18, area.bottom() + 22, QString::number(year));
        }

        painter.setPen(neon);
        painter.setFont(QFont("Arial", 14, QFont::Bold));
        painter.drawText(QRect(0, 8, width(), 28), Qt::AlignCenter, data.title);

        painter.setFont(QFont("Arial", 11, QFont::Bold));
        painter.drawText(QRect(0, height() - 34, width(), 20), Qt::AlignCenter, "Year");

        painter.save();
        painter.translate(20, height() / 2);
        painter.rotate(-90);
        painter.drawText(QRect(-120, -20, 240, 20), Qt::AlignCenter, "Millions USD");
        painter.restore();

        QPainterPath path;
        bool first = true;

        for (int i = 0; i < data.years.size(); ++i) {
            double x = mapX(data.years[i]);
            double y = mapY(valuesMillions[i]);
            if (first) {
                path.moveTo(x, y);
                first = false;
            } else {
                path.lineTo(x, y);
            }
        }

        painter.setPen(QPen(QColor(lineColor.red(), lineColor.green(), lineColor.blue(), 25), 8));
        painter.drawPath(path);

        painter.setPen(QPen(QColor(lineColor.red(), lineColor.green(), lineColor.blue(), 50), 5));
        painter.drawPath(path);

        painter.setPen(QPen(lineColor, 3));
        painter.drawPath(path);

        QVector<int> milestoneYears = {2030, 2035, 2040, 2045};

        painter.setFont(QFont("Arial", 9, QFont::Bold));
        for (int milestone : milestoneYears) {
            int idx = -1;
            for (int i = 0; i < data.years.size(); ++i) {
                if (data.years[i] == milestone) {
                    idx = i;
                    break;
                }
            }

            if (idx >= 0) {
                double x = mapX(data.years[idx]);
                double y = mapY(valuesMillions[idx]);

                painter.setPen(Qt::NoPen);
                painter.setBrush(lineColor);
                painter.drawEllipse(QPointF(x, y), 4.5, 4.5);

                painter.setPen(QPen(QColor("#39ff14")));
                QString moneyLabel = QString("$%1").arg(QString::number(data.valuesUsd[idx], 'f', 0));
                painter.drawText(QPointF(x - 30, y - 10), moneyLabel);
            }
        }

        QRect legendRect(area.right() - 250, area.top() + 12, 220, 44);
        painter.setPen(QPen(neon, 1));
        painter.setBrush(QColor(0, 0, 0, 180));
        painter.drawRoundedRect(legendRect, 8, 8);

        painter.setPen(QPen(lineColor, 3));
        painter.drawLine(legendRect.left() + 12, legendRect.center().y(),
                         legendRect.left() + 56, legendRect.center().y());

        painter.setPen(neon);
        painter.setFont(QFont("Arial", 9));
        painter.drawText(legendRect.left() + 66, legendRect.top() + 28,
                         "P Theory with decaying contraction");
    }

private:
    ChartData data;
};

class PowerEfficiencyCalculator : public QWidget {
public:
    explicit PowerEfficiencyCalculator(QWidget* parent = nullptr)
        : QWidget(parent) {
        bg = "#000000";
        neon = "#39ff14";
        defaultLine = "orange";

        setWindowTitle("Power Efficiency Theory Calculator | bitcoinversus.tech");
        resize(1320, 820);
        setStyleSheet(QString(R"(
            QWidget {
                background-color: %1;
                color: %2;
                font-family: Arial;
                font-size: 11pt;
            }
            QFrame#controlPanel {
                background-color: #000000;
                border: 1px solid #101010;
            }
            QLabel#titleLabel {
                color: %2;
                font-size: 15pt;
                font-weight: bold;
            }
            QLineEdit {
                background-color: #050505;
                color: %2;
                border: 1px solid %2;
                padding: 6px;
                selection-background-color: %2;
                selection-color: #000000;
            }
            QPushButton {
                background-color: #050505;
                color: %2;
                border: 1px solid %2;
                padding: 8px 12px;
                font-weight: bold;
            }
            QPushButton:hover {
                background-color: #101010;
            }
            QPushButton:pressed {
                background-color: #151515;
            }
        )").arg(bg, neon));

        buildLayout();
        setDefaults();
        updateChart();
    }

private:
    QString bg;
    QString neon;
    QString defaultLine;

    QLineEdit* v0Edit;
    QLineEdit* pEdit;
    QLineEdit* eEdit;
    QLineEdit* l0Edit;
    QLineEdit* dEdit;
    QLineEdit* startYearEdit;
    QLineEdit* endYearEdit;
    QLineEdit* lineColorEdit;
    QLineEdit* chartTitleEdit;
    ChartWidget* chartWidget;

    void buildLayout() {
        auto* rootLayout = new QHBoxLayout(this);
        rootLayout->setContentsMargins(12, 12, 12, 12);
        rootLayout->setSpacing(12);

        auto* controlPanel = new QFrame;
        controlPanel->setObjectName("controlPanel");
        controlPanel->setFixedWidth(360);

        auto* controlLayout = new QVBoxLayout(controlPanel);
        controlLayout->setContentsMargins(14, 14, 14, 14);
        controlLayout->setSpacing(10);

        auto* brandRow = new QHBoxLayout;
        QLabel* logoLabel = new QLabel;
        logoLabel->setFixedSize(30, 30);
        logoLabel->setAlignment(Qt::AlignCenter);

        if (QFile::exists("bitcoinversus.tek.jpg")) {
            QPixmap pix("bitcoinversus.tek.jpg");
            if (!pix.isNull()) {
                logoLabel->setPixmap(pix.scaled(28, 28, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            } else {
                logoLabel->setText("B");
                logoLabel->setStyleSheet("font-weight: bold; font-size: 12pt;");
            }
        } else {
            logoLabel->setText("B");
            logoLabel->setStyleSheet("font-weight: bold; font-size: 12pt;");
        }

        QLabel* siteLabel = new QLabel("bitcoinversus.tech");
        siteLabel->setObjectName("titleLabel");

        brandRow->addWidget(logoLabel);
        brandRow->addWidget(siteLabel);
        brandRow->addStretch();

        QLabel* calcLabel = new QLabel("Power Efficiency Theory Calculator");
        calcLabel->setObjectName("titleLabel");

        controlLayout->addLayout(brandRow);
        controlLayout->addWidget(calcLabel);

        auto* form = new QFormLayout;
        form->setLabelAlignment(Qt::AlignLeft);
        form->setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
        form->setHorizontalSpacing(12);
        form->setVerticalSpacing(8);

        v0Edit = new QLineEdit;
        pEdit = new QLineEdit;
        eEdit = new QLineEdit;
        l0Edit = new QLineEdit;
        dEdit = new QLineEdit;
        startYearEdit = new QLineEdit;
        endYearEdit = new QLineEdit;
        lineColorEdit = new QLineEdit;
        chartTitleEdit = new QLineEdit;

        form->addRow("Start Value V0", v0Edit);
        form->addRow("Power Growth p", pEdit);
        form->addRow("Efficiency Improvement e", eEdit);
        form->addRow("Initial Lag L0", l0Edit);
        form->addRow("Lag Decay d", dEdit);
        form->addRow("Start Year", startYearEdit);
        form->addRow("End Year", endYearEdit);
        form->addRow("Line Color", lineColorEdit);
        form->addRow("Chart Title", chartTitleEdit);

        controlLayout->addLayout(form);

        auto* buttonRow = new QHBoxLayout;
        QPushButton* generateBtn = new QPushButton("Generate Chart");
        QPushButton* resetBtn = new QPushButton("Reset Defaults");

        buttonRow->addWidget(generateBtn);
        buttonRow->addWidget(resetBtn);
        controlLayout->addLayout(buttonRow);

        QLabel* infoBox = new QLabel(
            "Equation:\n"
            "V(t) = V0 * ((1+p)/(1-e))^x * (1 - L0*(1-d)^x)\n\n"
            "Use decimals:\n"
            "10% = 0.10\n"
            "5% = 0.05\n"
            "15% = 0.15"
            );
        infoBox->setStyleSheet("font-family: Consolas; font-size: 10pt; color: #39ff14;");
        infoBox->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        controlLayout->addWidget(infoBox);
        controlLayout->addStretch();

        chartWidget = new ChartWidget;

        rootLayout->addWidget(controlPanel);
        rootLayout->addWidget(chartWidget, 1);

        connect(generateBtn, &QPushButton::clicked, this, [this]() {
            updateChart();
        });

        connect(resetBtn, &QPushButton::clicked, this, [this]() {
            setDefaults();
            updateChart();
        });
    }

    void setDefaults() {
        v0Edit->setText("75000");
        pEdit->setText("0.10");
        eEdit->setText("0.05");
        l0Edit->setText("0.90");
        dEdit->setText("0.15");
        startYearEdit->setText("2026");
        endYearEdit->setText("2046");
        lineColorEdit->setText(defaultLine);
        chartTitleEdit->setText("Power Efficiency Compounding Scenarios");
    }

    bool parseDouble(QLineEdit* edit, const QString& fieldName, double& out) {
        bool ok = false;
        out = edit->text().trimmed().toDouble(&ok);
        if (!ok) {
            QMessageBox::critical(this, "Invalid Input", fieldName + " must be a valid number.");
            return false;
        }
        return true;
    }

    bool parseInt(QLineEdit* edit, const QString& fieldName, int& out) {
        bool ok = false;
        out = edit->text().trimmed().toInt(&ok);
        if (!ok) {
            QMessageBox::critical(this, "Invalid Input", fieldName + " must be a valid integer.");
            return false;
        }
        return true;
    }

    void updateChart() {
        double v0, p, e, l0, d;
        int startYear, endYear;

        if (!parseDouble(v0Edit, "Start Value V0", v0)) return;
        if (!parseDouble(pEdit, "Power Growth p", p)) return;
        if (!parseDouble(eEdit, "Efficiency Improvement e", e)) return;
        if (!parseDouble(l0Edit, "Initial Lag L0", l0)) return;
        if (!parseDouble(dEdit, "Lag Decay d", d)) return;
        if (!parseInt(startYearEdit, "Start Year", startYear)) return;
        if (!parseInt(endYearEdit, "End Year", endYear)) return;

        QString lineColor = lineColorEdit->text().trimmed();
        if (lineColor.isEmpty()) lineColor = defaultLine;

        QString chartTitle = chartTitleEdit->text().trimmed();
        if (chartTitle.isEmpty()) chartTitle = "Power Efficiency Compounding Scenarios";

        if (endYear <= startYear) {
            QMessageBox::critical(this, "Invalid Input", "End year must be greater than start year.");
            return;
        }

        if (e >= 1.0) {
            QMessageBox::critical(this, "Invalid Input", "Efficiency improvement e must be less than 1.");
            return;
        }

        if (l0 >= 1.5) {
            QMessageBox::critical(this, "Invalid Input", "Initial lag L0 is too large for this chart.");
            return;
        }

        double growth = (1.0 + p) / (1.0 - e);

        ChartData chartData;
        chartData.title = chartTitle;
        chartData.lineColorName = lineColor;

        for (int year = startYear; year <= endYear; ++year) {
            int x = year - startYear;
            double vBase = v0 * std::pow(growth, static_cast<double>(x));
            double lagTerm = 1.0 - l0 * std::pow(1.0 - d, static_cast<double>(x));
            double vDecay = vBase * lagTerm;

            chartData.years.push_back(year);
            chartData.valuesUsd.push_back(vDecay);
        }

        chartData.valid = true;
        chartWidget->setChartData(chartData);
    }
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    PowerEfficiencyCalculator window;
    window.show();

    return app.exec();
}