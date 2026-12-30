#include <QApplication>
#include <QDebug>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QVBoxLayout>
#include <QWidget>

#include "range_slider.hpp"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QWidget window;
    window.setWindowTitle("QRangeSlider — Interactive Feature Demo");
    window.resize(1160, 740);

    // Base styling for demo containers only (sliders remain native unless styled)
    const QString baseCardQss = R"(
        QFrame#DemoCard {
            background-color: palette(base);
            border: 1px solid palette(mid);
            border-radius: 8px;
        }
        QLabel#CardTitle {
            font-weight: 600;
        }
        QLabel#ValuePill {
            background-color: palette(alternate-base);
            border: 1px solid palette(mid);
            border-radius: 4px;
            padding: 2px 7px;
            font-family: Consolas, "Cascadia Code", monospace;
            font-size: 11px;
        }
        QLabel#SectionHeader {
            font-weight: 700;
            font-size: 13px;
            padding-bottom: 2px;
        }
    )";

    app.setStyleSheet(baseCardQss);

    // Per-widget QSS themes (local overrides)
    const QString customQss = R"(
        RangeSlider {
            qproperty-grooveThickness: 6;
            qproperty-grooveRadius: 3;
            qproperty-addPageColor: #3a3f4b;
            qproperty-subPageColor: #ff6b35;
            qproperty-handleSize: 16;
            qproperty-handleBorderWidth: 2;
            qproperty-handleRadius: 8;
            qproperty-handleColor: #ffffff;
            qproperty-handleBorderColor: #ff6b35;
            qproperty-handleHoverColor: #ffe5dc;
            qproperty-handlePressedColor: #d94e1f;
        }
    )";

    const QString grooveOnlyQss = R"(
        RangeSlider {
            qproperty-grooveThickness: 8;
            qproperty-grooveRadius: 4;
            qproperty-addPageColor: #3a3f4b;
            qproperty-subPageColor: #2ecc71;
        }
    )";

    const QString handleOnlyQss = R"(
        RangeSlider {
            qproperty-handleSize: 18;
            qproperty-handleBorderWidth: 2;
            qproperty-handleRadius: 9;
            qproperty-handleColor: #ffffff;
            qproperty-handleBorderColor: #3b82f6;
            qproperty-handleHoverColor: #dbeafe;
            qproperty-handlePressedColor: #1d4ed8;
        }
    )";

    // Global QSS themes for runtime switching test
    const QString globalDarkOrange = R"(
        RangeSlider {
            qproperty-grooveThickness: 8;
            qproperty-grooveRadius: 4;
            qproperty-addPageColor: #2b303b;
            qproperty-subPageColor: #ff6b35;
            qproperty-handleSize: 18;
            qproperty-handleBorderWidth: 2;
            qproperty-handleRadius: 9;
            qproperty-handleColor: #ffffff;
            qproperty-handleBorderColor: #ff6b35;
        }
    )";

    const QString tickCustomQss = R"(
        RangeSlider {
            qproperty-grooveThickness: 6;
            qproperty-grooveRadius: 3;
            qproperty-addPageColor: #3a3f4b;
            qproperty-subPageColor: #0ea5e9;
            qproperty-handleSize: 16;
            qproperty-handleBorderWidth: 2;
            qproperty-handleRadius: 9;
            qproperty-handleColor: #ffffff;
            qproperty-handleBorderColor: #0ea5e9;
            qproperty-tickColor: #0ea5e9;
            qproperty-tickLength: 6;
            qproperty-tickOffset: 3;
        }
    )";

    const QString globalMinimalAccent = R"(
        RangeSlider {
            qproperty-subPageColor: #8b5cf6;
        }
    )";

    auto makeCard = [](const QString &title, QWidget *slider, QLabel **outPill) {
        auto *card = new QFrame();
        card->setObjectName("DemoCard");
        auto *vbox = new QVBoxLayout(card);
        vbox->setContentsMargins(12, 8, 12, 10);
        vbox->setSpacing(6);

        auto *topRow = new QHBoxLayout();
        auto *lblTitle = new QLabel(title);
        lblTitle->setObjectName("CardTitle");
        auto *pill = new QLabel();
        pill->setObjectName("ValuePill");
        pill->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

        topRow->addWidget(lblTitle);
        topRow->addStretch();
        topRow->addWidget(pill);

        vbox->addLayout(topRow);
        vbox->addWidget(slider);

        if (outPill) {
            *outPill = pill;
        }
        return card;
    };

    auto bindHorizontalCard = [&](QVBoxLayout *col, const QString &title, RangeSlider *rs) {
        QLabel *pill = nullptr;
        col->addWidget(makeCard(title, rs, &pill));
        auto updateText = [pill, rs]() {
            pill->setText(QString("[%1 .. %2]  |  1st: %3  2nd: %4")
                              .arg(rs->effectiveFirstValue(), 0, 'f', 2)
                              .arg(rs->effectiveSecondValue(), 0, 'f', 2)
                              .arg(rs->firstValue(), 0, 'f', 2)
                              .arg(rs->secondValue(), 0, 'f', 2));
        };
        updateText();
        QObject::connect(rs, &RangeSlider::firstValueChanged, pill, updateText);
        QObject::connect(rs, &RangeSlider::secondValueChanged, pill, updateText);
    };
    auto *rootLayout = new QVBoxLayout(&window);
    rootLayout->setContentsMargins(14, 10, 14, 14);
    rootLayout->setSpacing(10);

    // Top bar to test runtime global stylesheet switching & unpolish() behavior
    auto *themeBar = new QHBoxLayout();
    auto *lblTheme = new QLabel("Global QSS Theme Test:");
    lblTheme->setObjectName("SectionHeader");

    auto *btnNative = new QPushButton("1. Native (Reset QSS)");
    auto *btnDarkOrange = new QPushButton("2. Dark Orange (Full QSS)");
    auto *btnMinimalAccent = new QPushButton("3. Minimal Accent Only (Partial Reset)");

    themeBar->addWidget(lblTheme);
    themeBar->addWidget(btnNative);
    themeBar->addWidget(btnDarkOrange);
    themeBar->addWidget(btnMinimalAccent);
    themeBar->addStretch();
    rootLayout->addLayout(themeBar);

    QObject::connect(btnNative, &QPushButton::clicked, [&]() { app.setStyleSheet(baseCardQss); });
    QObject::connect(btnDarkOrange, &QPushButton::clicked, [&]() {
        app.setStyleSheet(baseCardQss + globalDarkOrange);
    });
    QObject::connect(btnMinimalAccent, &QPushButton::clicked, [&]() {
        app.setStyleSheet(baseCardQss + globalMinimalAccent);
    });

    auto *mainLayout = new QHBoxLayout();
    mainLayout->setSpacing(14);
    rootLayout->addLayout(mainLayout, 1);

    // ================= LEFT COLUMN: HORIZONTAL (Scrollable) =================
    auto *scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    auto *leftContainer = new QWidget();
    auto *leftCol = new QVBoxLayout(leftContainer);
    leftCol->setContentsMargins(0, 0, 6, 0);
    leftCol->setSpacing(8);

    auto *hHeader = new QLabel("Horizontal Controls");
    hHeader->setObjectName("SectionHeader");
    leftCol->addWidget(hHeader);

    // H1. Reference QSlider
    auto *refH = new QSlider(Qt::Horizontal);
    refH->setRange(0, 100);
    refH->setValue(50);
    QLabel *pillRefH = nullptr;
    leftCol->addWidget(makeCard("H1. Standard QSlider (Reference)", refH, &pillRefH));
    pillRefH->setText("50");
    QObject::connect(refH, &QSlider::valueChanged, pillRefH, [pillRefH](int v) {
        pillRefH->setText(QString::number(v));
    });

    // H2. Standard Native
    auto *hNormal = new RangeSlider(Qt::Horizontal);
    hNormal->setValues(0.25, 0.75);
    bindHorizontalCard(leftCol, "H2. Native RangeSlider", hNormal);

    // H3. Overlapping Handles
    auto *hOverlap = new RangeSlider(Qt::Horizontal);
    hOverlap->setCrossingEnabled(false);
    hOverlap->setValues(0.5, 0.5);
    bindHorizontalCard(leftCol, "H3. Overlapping (No Crossing)", hOverlap);

    // H4. Crossing + SnapAlways
    auto *hCrossingSnap = new RangeSlider(Qt::Horizontal);
    hCrossingSnap->setCrossingEnabled(true);
    hCrossingSnap->setSnapMode(RangeSlider::SnapMode::SnapAlways);
    hCrossingSnap->setStepSize(0.1);
    hCrossingSnap->setValues(0.2, 0.8);
    bindHorizontalCard(leftCol, "H4. Crossing + SnapAlways (0.1)", hCrossingSnap);

    // H5. SnapOnRelease + live = false
    auto *hSnapRelease = new RangeSlider(Qt::Horizontal);
    hSnapRelease->setSnapMode(RangeSlider::SnapMode::SnapOnRelease);
    hSnapRelease->setStepSize(0.2);
    hSnapRelease->setLive(false);
    hSnapRelease->setValues(0.2, 0.8);
    bindHorizontalCard(leftCol, "H5. SnapOnRelease (0.2) + live=false", hSnapRelease);
    QObject::connect(hSnapRelease, &RangeSlider::firstMoved, [hSnapRelease]() {
        qDebug() << "H5 firstMoved (on release):" << hSnapRelease->effectiveFirstValue();
    });
    QObject::connect(hSnapRelease, &RangeSlider::secondMoved, [hSnapRelease]() {
        qDebug() << "H5 secondMoved (on release):" << hSnapRelease->effectiveSecondValue();
    });

    // H6. Mirrored
    auto *hMirrored = new RangeSlider(Qt::Horizontal);
    hMirrored->setMirrored(true);
    hMirrored->setValues(0.2, 0.7);
    bindHorizontalCard(leftCol, "H6. Mirrored (Right -> Left)", hMirrored);

    // H7. Inverted Range
    auto *hInverted = new RangeSlider(Qt::Horizontal);
    hInverted->setFrom(100.0);
    hInverted->setTo(0.0);
    hInverted->setValues(80.0, 30.0);
    bindHorizontalCard(leftCol, "H7. Inverted Range (100 -> 0)", hInverted);

    // H8. Disabled
    auto *hDisabled = new RangeSlider(Qt::Horizontal);
    hDisabled->setValues(0.3, 0.7);
    hDisabled->setEnabled(false);
    bindHorizontalCard(leftCol, "H8. Disabled (Native)", hDisabled);

    // H9. Custom Groove Only (Native Handles)
    auto *hGrooveOnly = new RangeSlider(Qt::Horizontal);
    hGrooveOnly->setValues(0.25, 0.75);
    hGrooveOnly->setStyleSheet(grooveOnlyQss);
    bindHorizontalCard(leftCol, "H9. QSS: Groove Only (Native Handles)", hGrooveOnly);

    // H10. Custom Handle Only (Native Groove)
    auto *hHandleOnly = new RangeSlider(Qt::Horizontal);
    hHandleOnly->setValues(0.25, 0.75);
    hHandleOnly->setStyleSheet(handleOnlyQss);
    bindHorizontalCard(leftCol, "H10. QSS: Handle Only (Native Groove)", hHandleOnly);

    // H11. Full Custom QSS (Groove + Handles)
    auto *hStyled = new RangeSlider(Qt::Horizontal);
    hStyled->setValues(0.3, 0.7);
    hStyled->setStyleSheet(customQss);
    bindHorizontalCard(leftCol, "H11. QSS: Full Custom Theme", hStyled);

    // H12. Native TicksBelow (interval 0.1)
    auto *hTicksBelow = new RangeSlider(Qt::Horizontal);
    hTicksBelow->setTickPosition(QSlider::TicksBelow);
    hTicksBelow->setTickInterval(0.1);
    hTicksBelow->setValues(0.2, 0.8);
    bindHorizontalCard(leftCol, "H12. Native TicksBelow (0.1)", hTicksBelow);

    // H13. Native TicksBothSides + SnapAlways
    auto *hTicksBoth = new RangeSlider(Qt::Horizontal);
    hTicksBoth->setTickPosition(QSlider::TicksBothSides);
    hTicksBoth->setStepSize(0.1);
    hTicksBoth->setSnapMode(RangeSlider::SnapMode::SnapAlways);
    hTicksBoth->setValues(0.3, 0.7);
    bindHorizontalCard(leftCol, "H13. TicksBothSides + Snap (0.1)", hTicksBoth);

    // H14. Custom QSS Theme + TicksBothSides
    auto *hTicksQss = new RangeSlider(Qt::Horizontal);
    hTicksQss->setTickPosition(QSlider::TicksBothSides);
    hTicksQss->setTickInterval(0.1);
    hTicksQss->setValues(0.2, 0.8);
    hTicksQss->setStyleSheet(tickCustomQss);
    bindHorizontalCard(leftCol, "H14. QSS Custom TicksBothSides", hTicksQss);

    leftCol->addStretch();
    scrollArea->setWidget(leftContainer);
    mainLayout->addWidget(scrollArea, 3);
    // ================= RIGHT COLUMN: VERTICAL CARD =================
    auto *rightCol = new QVBoxLayout();
    rightCol->setSpacing(8);

    auto *vHeader = new QLabel("Vertical Controls");
    vHeader->setObjectName("SectionHeader");
    rightCol->addWidget(vHeader);

    auto *vertCard = new QFrame();
    vertCard->setObjectName("DemoCard");
    auto *vertRow = new QHBoxLayout(vertCard);
    vertRow->setContentsMargins(12, 12, 12, 12);
    vertRow->setSpacing(10);

    auto addVertRange = [&](const QString &shortName, RangeSlider *rs) {
        auto *box = new QVBoxLayout();
        box->setSpacing(6);

        auto *lblTitle = new QLabel(shortName);
        lblTitle->setObjectName("CardTitle");
        lblTitle->setAlignment(Qt::AlignCenter);

        auto *pillTop = new QLabel();
        pillTop->setObjectName("ValuePill");
        pillTop->setAlignment(Qt::AlignCenter);

        auto *pillBot = new QLabel();
        pillBot->setObjectName("ValuePill");
        pillBot->setAlignment(Qt::AlignCenter);

        auto updateVert = [pillTop, pillBot, rs]() {
            pillTop->setText(QString::number(rs->effectiveSecondValue(), 'f', 2));
            pillBot->setText(QString::number(rs->effectiveFirstValue(), 'f', 2));
        };
        updateVert();
        QObject::connect(rs, &RangeSlider::firstValueChanged, pillTop, updateVert);
        QObject::connect(rs, &RangeSlider::secondValueChanged, pillTop, updateVert);

        box->addWidget(lblTitle);
        box->addWidget(pillTop);
        box->addWidget(rs, 1, Qt::AlignHCenter);
        box->addWidget(pillBot);
        vertRow->addLayout(box);
    };

    // V1. Reference QSlider
    {
        auto *box = new QVBoxLayout();
        box->setSpacing(6);

        auto *lblTitle = new QLabel("V1 Ref");
        lblTitle->setObjectName("CardTitle");
        lblTitle->setAlignment(Qt::AlignCenter);

        auto *pill = new QLabel("50");
        pill->setObjectName("ValuePill");
        pill->setAlignment(Qt::AlignCenter);

        auto *refV = new QSlider(Qt::Vertical);
        refV->setRange(0, 100);
        refV->setValue(50);
        QObject::connect(refV, &QSlider::valueChanged, pill, [pill](int v) {
            pill->setText(QString::number(v));
        });

        box->addWidget(lblTitle);
        box->addWidget(pill);
        box->addWidget(refV, 1, Qt::AlignHCenter);
        box->addSpacing(22);
        vertRow->addLayout(box);
    }

    auto *vNormal = new RangeSlider(Qt::Vertical);
    vNormal->setValues(0.25, 0.75);
    addVertRange("V2 Nat", vNormal);

    auto *vOverlap = new RangeSlider(Qt::Vertical);
    vOverlap->setCrossingEnabled(false);
    vOverlap->setValues(0.5, 0.5);
    addVertRange("V3 Ovr", vOverlap);

    auto *vCrossingSnap = new RangeSlider(Qt::Vertical);
    vCrossingSnap->setCrossingEnabled(true);
    vCrossingSnap->setSnapMode(RangeSlider::SnapMode::SnapAlways);
    vCrossingSnap->setStepSize(0.1);
    vCrossingSnap->setValues(0.2, 0.8);
    addVertRange("V4 Sn", vCrossingSnap);

    auto *vMirrored = new RangeSlider(Qt::Vertical);
    vMirrored->setMirrored(true);
    vMirrored->setValues(0.2, 0.7);
    addVertRange("V5 Mir", vMirrored);

    auto *vDisabled = new RangeSlider(Qt::Vertical);
    vDisabled->setValues(0.3, 0.7);
    vDisabled->setEnabled(false);
    addVertRange("V6 Dis", vDisabled);

    auto *vGrooveOnly = new RangeSlider(Qt::Vertical);
    vGrooveOnly->setValues(0.25, 0.75);
    vGrooveOnly->setStyleSheet(grooveOnlyQss);
    addVertRange("V7 Grv", vGrooveOnly);

    auto *vHandleOnly = new RangeSlider(Qt::Vertical);
    vHandleOnly->setValues(0.25, 0.75);
    vHandleOnly->setStyleSheet(handleOnlyQss);
    addVertRange("V8 Hdl", vHandleOnly);

    auto *vStyled = new RangeSlider(Qt::Vertical);
    vStyled->setValues(0.3, 0.7);
    vStyled->setStyleSheet(customQss);
    addVertRange("V9 QSS", vStyled);

    auto *vTicksRight = new RangeSlider(Qt::Vertical);
    vTicksRight->setTickPosition(QSlider::TicksRight);
    vTicksRight->setTickInterval(0.1);
    vTicksRight->setValues(0.2, 0.8);
    addVertRange("V10 TckR", vTicksRight);

    auto *vTicksBothQss = new RangeSlider(Qt::Vertical);
    vTicksBothQss->setTickPosition(QSlider::TicksBothSides);
    vTicksBothQss->setTickInterval(0.1);
    vTicksBothQss->setValues(0.3, 0.7);
    vTicksBothQss->setStyleSheet(tickCustomQss);
    addVertRange("V11 TckB", vTicksBothQss);

    rightCol->addWidget(vertCard, 1);
    mainLayout->addLayout(rightCol, 2);

    window.show();
    return app.exec();
}
