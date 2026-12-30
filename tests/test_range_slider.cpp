#include <QApplication>
#include <QEvent>
#include <QtTest>

#include "range_slider.hpp"
#include "range_slider_style.hpp"

class TestRangeSlider : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        if (!qobject_cast<RangeSliderStyle *>(QApplication::style())) {
            QApplication::setStyle(new RangeSliderStyle());
        }
    }

    void testClampingAndCrossing()
    {
        RangeSlider slider;
        slider.setFrom(0.0);
        slider.setTo(100.0);

        slider.setCrossingEnabled(false);
        slider.setValues(30.0, 70.0);
        slider.setFirstValue(80.0);
        QCOMPARE(slider.firstValue(), 70.0);
        QCOMPARE(slider.secondValue(), 70.0);
        QCOMPARE(slider.effectiveFirstValue(), 70.0);
        QCOMPARE(slider.effectiveSecondValue(), 70.0);
        QVERIFY(!slider.handlesCrossed());

        slider.setCrossingEnabled(true);
        slider.setValues(85.0, 40.0);
        QVERIFY(slider.handlesCrossed());
        QCOMPARE(slider.firstValue(), 85.0);
        QCOMPARE(slider.secondValue(), 40.0);
        QCOMPARE(slider.effectiveFirstValue(), 40.0);
        QCOMPARE(slider.effectiveSecondValue(), 85.0);

        // Disabling crossing automatically sorts values back into ascending order
        slider.setCrossingEnabled(false);
        QVERIFY(!slider.handlesCrossed());
        QCOMPARE(slider.firstValue(), 40.0);
        QCOMPARE(slider.secondValue(), 85.0);
    }

    void testInvertedRangeAndMirrored()
    {
        RangeSlider slider;
        slider.setFrom(100.0);
        slider.setTo(0.0);
        slider.setValues(80.0, 20.0);

        QCOMPARE(slider.effectiveFirstValue(), 80.0);
        QCOMPARE(slider.effectiveSecondValue(), 20.0);

        // With from > to, 20.0 is the lower numerical bound so firstValue stops at 20.0
        slider.setFirstValue(10.0);
        QCOMPARE(slider.firstValue(), 20.0);

        slider.setMirrored(true);
        QVERIFY(slider.mirrored());
    }

    void testSnapAlwaysAndSnapOnReleaseWithLive()
    {
        RangeSlider slider(Qt::Horizontal);
        slider.resize(220, 30);
        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setStepSize(2.0);
        slider.setSnapMode(RangeSlider::SnapMode::SnapOnRelease);
        slider.setLive(false);
        slider.setValues(2.0, 8.0);
        slider.show();
        QVERIFY(QTest::qWaitForWindowExposed(&slider));

        QSignalSpy spyMoved(&slider, &RangeSlider::firstMoved);
        QSignalSpy spyChanged(&slider, &RangeSlider::firstValueChanged);

        const QPoint handle1Pos(static_cast<int>(slider.width() * 0.2), slider.height() / 2);
        const QPoint midTarget(static_cast<int>(slider.width() * 0.48), slider.height() / 2);

        QTest::mousePress(&slider, Qt::LeftButton, Qt::NoModifier, handle1Pos);
        QTest::mouseMove(&slider, midTarget);
        QCOMPARE(spyMoved.count(), 0);
        QCOMPARE(spyChanged.count(), 0);
        // While dragging with live = false, firstValue() must still report the pre-drag value
        QCOMPARE(slider.firstValue(), 2.0);

        // Snaps to 4.0 and emits both signals only upon mouse release
        QTest::mouseRelease(&slider, Qt::LeftButton, Qt::NoModifier, midTarget);
        QCOMPARE(spyMoved.count(), 1);
        QCOMPARE(spyChanged.count(), 1);
        QCOMPARE(slider.effectiveFirstValue(), 4.0);

        // Switch to SnapAlways + live = true
        slider.setSnapMode(RangeSlider::SnapMode::SnapAlways);
        slider.setLive(true);
        const QPoint handle1At4(static_cast<int>(slider.width() * 0.4), slider.height() / 2);
        const QPoint near6(static_cast<int>(slider.width() * 0.58), slider.height() / 2);

        QTest::mousePress(&slider, Qt::LeftButton, Qt::NoModifier, handle1At4);
        QTest::mouseMove(&slider, near6);
        QCOMPARE(slider.effectiveFirstValue(), 6.0);
        QTest::mouseRelease(&slider, Qt::LeftButton, Qt::NoModifier, near6);
    }

    void testOverlappingHandlesDragResolution()
    {
        RangeSlider slider(Qt::Horizontal);
        slider.resize(220, 30);
        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setCrossingEnabled(false);
        slider.setValues(5.0, 5.0);
        slider.show();
        QVERIFY(QTest::qWaitForWindowExposed(&slider));

        const QPoint center = slider.rect().center();
        const QPoint leftTarget(static_cast<int>(slider.width() * 0.2), center.y());

        QTest::mousePress(&slider, Qt::LeftButton, Qt::NoModifier, center);
        QTest::mouseMove(&slider, leftTarget);
        QTest::mouseRelease(&slider, Qt::LeftButton, Qt::NoModifier, leftTarget);

        QVERIFY(slider.effectiveFirstValue() < 5.0);
        QCOMPARE(slider.effectiveSecondValue(), 5.0);
    }

    void testGrooveClickNearestHandle()
    {
        RangeSlider slider(Qt::Horizontal);
        slider.resize(220, 30);
        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setRangeDraggingEnabled(false); // <-- explizit für reines Groove-Jump-Verhalten
        slider.setValues(1.0, 9.0);
        slider.show();
        QVERIFY(QTest::qWaitForWindowExposed(&slider));

        // Click near handle 2 (~75%) moves handle 2 instead of handle 1
        const QPoint rightGroove(static_cast<int>(slider.width() * 0.75), slider.height() / 2);
        QTest::mouseClick(&slider, Qt::LeftButton, Qt::NoModifier, rightGroove);

        QCOMPARE(slider.effectiveFirstValue(), 1.0);
        QVERIFY(slider.effectiveSecondValue() < 8.5);
    }

    void testKeyboardWheelVerticalAndMirrored()
    {
        RangeSlider slider(Qt::Vertical);
        QVERIFY(slider.vertical());
        QVERIFY(!slider.horizontal());

        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setStepSize(1.0);
        slider.setCrossingEnabled(false);
        slider.setValues(3.0, 5.0);

        QTest::keyClick(&slider, Qt::Key_Up);
        QTest::keyClick(&slider, Qt::Key_Up);
        QCOMPARE(slider.effectiveFirstValue(), 5.0);

        // Further wheel-up steps must clamp against handle 2 at 5.0
        QWheelEvent wheelUp(
            QPointF(10, 10),
            QPointF(10, 10),
            QPoint(0, 0),
            QPoint(0, 120),
            Qt::NoButton,
            Qt::NoModifier,
            Qt::NoScrollPhase,
            false);
        QCoreApplication::sendEvent(&slider, &wheelUp);
        QCoreApplication::sendEvent(&slider, &wheelUp);

        QCOMPARE(slider.effectiveFirstValue(), 5.0);
        QCOMPARE(slider.effectiveSecondValue(), 5.0);

        QTest::keyClick(&slider, Qt::Key_Home);
        QCOMPARE(slider.effectiveFirstValue(), 0.0);

        QTest::keyClick(&slider, Qt::Key_End);
        QCOMPARE(slider.effectiveFirstValue(), 5.0);

        // Mirrored mode reverses arrow key direction (5.0 -> 4.0 on Key_Up)
        slider.setMirrored(true);
        QTest::keyClick(&slider, Qt::Key_Up);
        QCOMPARE(slider.effectiveFirstValue(), 4.0);
    }

    void testStepProgrammaticHelpersAndZeroSpanRange()
    {
        RangeSlider slider;
        slider.setFrom(0.0);
        slider.setTo(1.0);
        slider.setStepSize(0.25);
        slider.setValues(0.25, 0.75);

        slider.firstIncrease();
        QCOMPARE(slider.firstValue(), 0.50);
        slider.firstDecrease();
        QCOMPARE(slider.firstValue(), 0.25);

        slider.secondDecrease();
        QCOMPARE(slider.secondValue(), 0.50);
        slider.secondIncrease();
        QCOMPARE(slider.secondValue(), 0.75);

        // Degenerate range (from == to) must safely map to position 0.0 without NaN
        slider.setFrom(5.0);
        slider.setTo(5.0);
        QCOMPARE(slider.positionAt(5.0), 0.0);
        QCOMPARE(slider.valueAt(0.5), 5.0);
    }

    void testRuntimeOrientationSwitch()
    {
        RangeSlider slider(Qt::Horizontal);
        QVERIFY(slider.horizontal());
        QCOMPARE(slider.sizePolicy().horizontalPolicy(), QSizePolicy::Expanding);

        QSignalSpy spyOrientation(&slider, &RangeSlider::orientationChanged);
        slider.setOrientation(Qt::Vertical);

        QCOMPARE(spyOrientation.count(), 1);
        QVERIFY(slider.vertical());
        QCOMPARE(slider.sizePolicy().verticalPolicy(), QSizePolicy::Expanding);
    }

    void testQssPolishAndUnpolishReset()
    {
        RangeSlider slider;
        slider.setStyleSheet(R"(
            RangeSlider {
                qproperty-grooveThickness: 12;
                qproperty-handleSize: 28;
                qproperty-handleBorderWidth: 3;
                qproperty-subPageColor: #ff6b35;
                qproperty-handleColor: #ffffff;
            }
        )");
        slider.ensurePolished();

        QCOMPARE(slider.grooveThickness(), 12);
        QCOMPARE(slider.handleSize(), 28);
        QCOMPARE(slider.handleBorderWidth(), 3);
        QCOMPARE(slider.subPageColor(), QColor("#ff6b35"));

        // Clearing the stylesheet must reset all custom QSS properties back to unset defaults
        slider.setStyleSheet(QString());
        slider.ensurePolished();

        QCOMPARE(slider.grooveThickness(), -1);
        QCOMPARE(slider.handleSize(), -1);
        QCOMPARE(slider.handleBorderWidth(), -1);
        QVERIFY(!slider.subPageColor().isValid());
        QVERIFY(!slider.handleColor().isValid());
    }

    void testExtremeHandleGeometryNoClipping()
    {
        for (Qt::Orientation orient : {Qt::Horizontal, Qt::Vertical}) {
            RangeSlider slider(orient);
            slider.setValues(0.0, 1.0);
            slider.setStyleSheet(R"(
                RangeSlider {
                    qproperty-grooveThickness: 16;
                    qproperty-handleSize: 64;
                    qproperty-handleBorderWidth: 4;
                    qproperty-handleColor: #ffffff;
                }
            )");
            slider.ensurePolished();
            slider.resize(slider.sizeHint());

            QStyleOptionRangeSlider opt;
            opt.initFrom(&slider);
            opt.orientation = orient;
            opt.firstVisualPosition = 0.0;
            opt.secondVisualPosition = 1.0;
            opt.grooveThickness = slider.grooveThickness();
            opt.handleSize = slider.handleSize();
            opt.handleBorderWidth = slider.handleBorderWidth();
            opt.handleColor = slider.handleColor();

            const QRect r1 = slider.style()->subControlRect(
                RangeSliderStyle::CC_RangeSlider,
                &opt,
                QStyleOptionRangeSlider::SC_FirstHandle,
                &slider);
            const QRect r2 = slider.style()->subControlRect(
                RangeSliderStyle::CC_RangeSlider,
                &opt,
                QStyleOptionRangeSlider::SC_SecondHandle,
                &slider);

            QCOMPARE(r1.width(), 68);
            QCOMPARE(r1.height(), 68);
            QVERIFY(slider.rect().contains(r1));
            QVERIFY(slider.rect().contains(r2));
        }
    }
    void testDisabledWidgetIgnoresInput()
    {
        RangeSlider slider(Qt::Horizontal);
        slider.resize(220, 30);
        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setValues(2.0, 8.0);
        slider.setEnabled(false);
        slider.show();
        QVERIFY(QTest::qWaitForWindowExposed(&slider));

        QTest::mouseClick(&slider, Qt::LeftButton, Qt::NoModifier, slider.rect().center());
        QTest::keyClick(&slider, Qt::Key_Right);

        QCOMPARE(slider.firstValue(), 2.0);
        QCOMPARE(slider.secondValue(), 8.0);
    }

    void testOverlappedHandlesAtRangeEdgesAndGrooveClick()
    {
        RangeSlider slider(Qt::Horizontal);
        slider.resize(220, 30);
        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setCrossingEnabled(false);
        slider.setValues(0.0, 0.0);
        slider.show();
        QVERIFY(QTest::qWaitForWindowExposed(&slider));

        // Dragging right from overlapped (0.0, 0.0) must move only secondValue
        const QPoint leftEdge(10, slider.height() / 2);
        const QPoint midPoint(slider.width() / 2, slider.height() / 2);
        QTest::mousePress(&slider, Qt::LeftButton, Qt::NoModifier, leftEdge);
        QTest::mouseMove(&slider, midPoint);
        QTest::mouseRelease(&slider, Qt::LeftButton, Qt::NoModifier, midPoint);

        QCOMPARE(slider.effectiveFirstValue(), 0.0);
        QVERIFY(slider.effectiveSecondValue() > 3.0);

        // Groove click to the right of overlapped (5.0, 5.0) must move secondValue
        slider.setValues(5.0, 5.0);
        const QPoint rightGroove(static_cast<int>(slider.width() * 0.8), slider.height() / 2);
        QTest::mouseClick(&slider, Qt::LeftButton, Qt::NoModifier, rightGroove);

        QCOMPARE(slider.effectiveFirstValue(), 5.0);
        QVERIFY(slider.effectiveSecondValue() > 5.0);
    }

    void testTouchDragThreshold()
    {
        RangeSlider slider(Qt::Horizontal);
        slider.resize(220, 30);
        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setTouchDragThreshold(20.0);
        slider.setValues(2.0, 8.0);
        slider.show();
        QVERIFY(QTest::qWaitForWindowExposed(&slider));

        QPointingDevice *touchScreen = QTest::createTouchDevice();
        const QPoint startPos(static_cast<int>(slider.width() * 0.2), slider.height() / 2);
        const QPoint belowThreshold(startPos.x() + 10, startPos.y());
        const QPoint aboveThreshold(startPos.x() + 45, startPos.y());

        // Touch drag below threshold must not move the handle
        QTest::touchEvent(&slider, touchScreen).press(0, startPos);
        QTest::touchEvent(&slider, touchScreen).move(0, belowThreshold);
        QCOMPARE(slider.effectiveFirstValue(), 2.0);

        // Touch drag exceeding threshold starts moving the handle
        QTest::touchEvent(&slider, touchScreen).move(0, aboveThreshold);
        QVERIFY(slider.effectiveFirstValue() > 3.0);

        QTest::touchEvent(&slider, touchScreen).release(0, aboveThreshold);
    }

    void testWheelHoverPriorityAndNonLeftClickIgnored()
    {
        RangeSlider slider(Qt::Horizontal);
        slider.resize(220, 30);
        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setStepSize(1.0);
        slider.setValues(2.0, 8.0);
        slider.show();
        QVERIFY(QTest::qWaitForWindowExposed(&slider));

        // Right-click must not alter values
        QTest::mouseClick(&slider, Qt::RightButton, Qt::NoModifier, slider.rect().center());
        QCOMPARE(slider.firstValue(), 2.0);
        QCOMPARE(slider.secondValue(), 8.0);

        // Query exact center of second handle via the internal reference QSlider
        const auto *refSlider = slider.findChild<QSlider *>();
        QVERIFY(refSlider != nullptr);

        QStyleOptionRangeSlider opt;
        opt.initFrom(&slider);
        opt.orientation = Qt::Horizontal;
        opt.firstVisualPosition = 0.2;
        opt.secondVisualPosition = 0.8;
        opt.referenceSlider = refSlider;

        const QPoint handle2Pos = slider.style()
                                      ->subControlRect(
                                          RangeSliderStyle::CC_RangeSlider,
                                          &opt,
                                          QStyleOptionRangeSlider::SC_SecondHandle,
                                          &slider)
                                      .center();

        // Send MouseMove directly to trigger RangeSlider::mouseMoveEvent hover detection
        QMouseEvent hoverMove(
            QEvent::MouseMove,
            QPointF(handle2Pos),
            QPointF(slider.mapToGlobal(handle2Pos)),
            Qt::NoButton,
            Qt::NoButton,
            Qt::NoModifier);
        QCoreApplication::sendEvent(&slider, &hoverMove);

        QWheelEvent wheelDown(
            QPointF(handle2Pos),
            QPointF(slider.mapToGlobal(handle2Pos)),
            QPoint(0, 0),
            QPoint(0, -120),
            Qt::NoButton,
            Qt::NoModifier,
            Qt::NoScrollPhase,
            false);
        QCoreApplication::sendEvent(&slider, &wheelDown);

        QCOMPARE(slider.firstValue(), 2.0);
        QCOMPARE(slider.secondValue(), 7.0);
    }

    void testTickmarksPropertiesAndLayoutSize()
    {
        RangeSlider slider(Qt::Horizontal);
        QCOMPARE(slider.tickPosition(), QSlider::NoTicks);
        QCOMPARE(slider.tickInterval(), 0.0);

        const int baseHeight = slider.sizeHint().height();

        QSignalSpy spyPos(&slider, &RangeSlider::tickPositionChanged);
        QSignalSpy spyInt(&slider, &RangeSlider::tickIntervalChanged);

        // TicksBelow must expand the cross-axis sizeHint to accommodate bottom ticks
        slider.setTickPosition(QSlider::TicksBelow);
        QCOMPARE(spyPos.count(), 1);
        const int belowHeight = slider.sizeHint().height();
        QVERIFY(belowHeight > baseHeight);

        // TicksBothSides must reserve space on both sides of the track
        slider.setTickPosition(QSlider::TicksBothSides);
        QCOMPARE(spyPos.count(), 2);
        const int bothHeight = slider.sizeHint().height();
        QVERIFY(bothHeight > belowHeight);

        // Negative tick intervals must be rejected without emitting change signals
        slider.setTickInterval(-5.0);
        QCOMPARE(slider.tickInterval(), 0.0);
        QCOMPARE(spyInt.count(), 0);

        slider.setTickInterval(0.25);
        QCOMPARE(slider.tickInterval(), 0.25);
        QCOMPARE(spyInt.count(), 1);
    }
    void testTickmarksHandleOffsetAndPainting()
    {
        RangeSlider slider(Qt::Horizontal);
        slider.resize(240, 48);
        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setTickInterval(5.0);
        slider.setValues(2.0, 8.0);

        const auto *refSlider = slider.findChild<QSlider *>();
        QVERIFY(refSlider != nullptr);

        auto queryFirstHandleRect = [&]() {
            QStyleOptionRangeSlider opt;
            opt.initFrom(&slider);
            opt.orientation = Qt::Horizontal;
            opt.firstVisualPosition = 0.0;
            opt.secondVisualPosition = 1.0;
            opt.tickPosition = slider.tickPosition();
            opt.tickInterval = slider.tickInterval();
            opt.referenceSlider = refSlider;
            return slider.style()->subControlRect(
                RangeSliderStyle::CC_RangeSlider,
                &opt,
                QStyleOptionRangeSlider::SC_FirstHandle,
                &slider);
        };

        const int topWithoutTicks = queryFirstHandleRect().top();

        // TicksAbove must shift the handle downward to leave clearance for top tickmarks
        slider.setTickPosition(QSlider::TicksAbove);
        const QRect handleWithTicksAbove = queryFirstHandleRect();
        QVERIFY(handleWithTicksAbove.top() > topWithoutTicks);

        // Draw tickmarks directly into an offscreen image using identical option metrics
        const QColor markerColor("#ff00ff");
        QImage canvas(slider.size(), QImage::Format_ARGB32_Premultiplied);
        canvas.fill(Qt::transparent);
        {
            QPainter p(&canvas);
            QStyleOptionRangeSlider opt;
            opt.initFrom(&slider);
            opt.orientation = Qt::Horizontal;
            opt.subControls = QStyleOptionRangeSlider::SC_Tickmarks;
            opt.from = 0.0;
            opt.to = 10.0;
            opt.tickPosition = QSlider::TicksAbove;
            opt.tickInterval = 5.0;
            opt.tickColor = markerColor;
            opt.referenceSlider = refSlider;
            slider.style()->drawComplexControl(RangeSliderStyle::CC_RangeSlider, &opt, &p, &slider);
        }

        const int firstTickX = qRound(QRectF(handleWithTicksAbove).center().x());
        bool foundTickPixel = false;
        for (int y = 0; y < handleWithTicksAbove.top(); ++y) {
            if (canvas.pixelColor(firstTickX, y) == markerColor) {
                foundTickPixel = true;
                break;
            }
        }
        QVERIFY(foundTickPixel);

        // Density guard (> 500 ticks) must skip drawing any tick pixels
        canvas.fill(Qt::transparent);
        {
            QPainter p(&canvas);
            QStyleOptionRangeSlider opt;
            opt.initFrom(&slider);
            opt.orientation = Qt::Horizontal;
            opt.subControls = QStyleOptionRangeSlider::SC_Tickmarks;
            opt.from = 0.0;
            opt.to = 10.0;
            opt.tickPosition = QSlider::TicksAbove;
            opt.tickInterval = 0.0001;
            opt.tickColor = markerColor;
            opt.referenceSlider = refSlider;
            slider.style()->drawComplexControl(RangeSliderStyle::CC_RangeSlider, &opt, &p, &slider);
        }

        bool foundGuardedPixel = false;
        for (int y = 0; y < handleWithTicksAbove.top(); ++y) {
            if (canvas.pixelColor(firstTickX, y) == markerColor) {
                foundGuardedPixel = true;
                break;
            }
        }
        QVERIFY(!foundGuardedPixel);
    }

    void testTickmarksQssPolishAndUnpolish()
    {
        RangeSlider slider;
        slider.setTickPosition(QSlider::TicksBelow);
        slider.setStyleSheet(R"(
            RangeSlider {
                qproperty-tickColor: #ff6b35;
                qproperty-tickLength: 9;
                qproperty-tickOffset: 4;
            }
        )");
        slider.ensurePolished();

        QCOMPARE(slider.tickColor(), QColor("#ff6b35"));
        QCOMPARE(slider.tickLength(), 9);
        QCOMPARE(slider.tickOffset(), 4);

        // Clearing the stylesheet must reset all custom tick properties to their defaults
        slider.setStyleSheet(QString());
        slider.ensurePolished();

        QVERIFY(!slider.tickColor().isValid());
        QCOMPARE(slider.tickLength(), -1);
        QCOMPARE(slider.tickOffset(), -1);
    }

    void testIndividualQssOverridesAndNonFiniteInputs()
    {
        // Each individual QSS property must toggle custom groove or handle detection
        const QStringList grooveRules = {
            "qproperty-grooveColor: #112233;",
            "qproperty-addPageColor: #223344;",
            "qproperty-subPageColor: #334455;",
            "qproperty-subPageDisabledColor: #445566;",
            "qproperty-grooveThickness: 10;",
            "qproperty-grooveRadius: 5;",
        };
        for (const QString &rule : grooveRules) {
            RangeSlider s;
            s.setStyleSheet(QString("RangeSlider { %1 }").arg(rule));
            s.ensurePolished();
            QStyleOptionRangeSlider opt;
            opt.initFrom(&s);
            opt.grooveColor = s.grooveColor();
            opt.addPageColor = s.addPageColor();
            opt.subPageColor = s.subPageColor();
            opt.subPageDisabledColor = s.subPageDisabledColor();
            opt.grooveThickness = s.grooveThickness();
            opt.grooveRadius = s.grooveRadius();
            QVERIFY2(opt.hasCustomGroove(), qPrintable(rule));
            QVERIFY2(!opt.hasCustomHandle(), qPrintable(rule));
        }

        const QStringList handleRules = {
            "qproperty-handleColor: #ffffff;",
            "qproperty-handleBorderColor: #000000;",
            "qproperty-handleHoverColor: #eeeeee;",
            "qproperty-handleHoverBorderColor: #dddddd;",
            "qproperty-handlePressedColor: #cccccc;",
            "qproperty-handlePressedBorderColor: #bbbbbb;",
            "qproperty-handleDisabledColor: #aaaaaa;",
            "qproperty-handleSize: 22;",
            "qproperty-handleRadius: 11;",
            "qproperty-handleBorderWidth: 2;",
        };
        for (const QString &rule : handleRules) {
            RangeSlider s;
            s.setStyleSheet(QString("RangeSlider { %1 }").arg(rule));
            s.ensurePolished();
            QStyleOptionRangeSlider opt;
            opt.initFrom(&s);
            opt.handleColor = s.handleColor();
            opt.handleBorderColor = s.handleBorderColor();
            opt.handleHoverColor = s.handleHoverColor();
            opt.handleHoverBorderColor = s.handleHoverBorderColor();
            opt.handlePressedColor = s.handlePressedColor();
            opt.handlePressedBorderColor = s.handlePressedBorderColor();
            opt.handleDisabledColor = s.handleDisabledColor();
            opt.handleSize = s.handleSize();
            opt.handleRadius = s.handleRadius();
            opt.handleBorderWidth = s.handleBorderWidth();
            QVERIFY2(opt.hasCustomHandle(), qPrintable(rule));
            QVERIFY2(!opt.hasCustomGroove(), qPrintable(rule));
        }

        // Non-finite values (NaN / Infinity) must be ignored without corrupting state
        RangeSlider slider;
        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setValues(3.0, 7.0);

        const double nanVal = std::numeric_limits<double>::quiet_NaN();
        const double infVal = std::numeric_limits<double>::infinity();

        slider.setFrom(nanVal);
        slider.setTo(infVal);
        slider.setValues(nanVal, infVal);
        slider.setStepSize(nanVal);
        slider.setTickInterval(infVal);

        QCOMPARE(slider.from(), 0.0);
        QCOMPARE(slider.to(), 10.0);
        QCOMPARE(slider.firstValue(), 3.0);
        QCOMPARE(slider.secondValue(), 7.0);
    }

    void testGrooveClickWithLiveFalse()
    {
        RangeSlider slider(Qt::Horizontal);
        slider.resize(220, 30);
        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setRangeDraggingEnabled(false); // <-- explizit für reines Groove-Jump-Verhalten
        slider.setLive(false);
        slider.setValues(1.0, 9.0);
        slider.show();
        QVERIFY(QTest::qWaitForWindowExposed(&slider));

        QSignalSpy spySecondMoved(&slider, &RangeSlider::secondMoved);
        QSignalSpy spySecondChanged(&slider, &RangeSlider::secondValueChanged);

        // Click on the right side of the groove (~75%): while pressed, value & signals must stay deferred
        const QPoint rightGroove(static_cast<int>(slider.width() * 0.75), slider.height() / 2);
        QTest::mousePress(&slider, Qt::LeftButton, Qt::NoModifier, rightGroove);

        QCOMPARE(slider.secondValue(), 9.0);
        QCOMPARE(spySecondMoved.count(), 0);
        QCOMPARE(spySecondChanged.count(), 0);

        // Upon release, the new value is committed and signals are emitted once
        QTest::mouseRelease(&slider, Qt::LeftButton, Qt::NoModifier, rightGroove);

        QVERIFY(slider.secondValue() < 8.5);
        QCOMPARE(spySecondMoved.count(), 1);
        QCOMPARE(spySecondChanged.count(), 1);
    }
    void testRangeDraggingSpanPreservationAndBoundaryClamping()
    {
        RangeSlider slider(Qt::Horizontal);
        slider.resize(220, 30);
        slider.setFrom(0.0);
        slider.setTo(10.0);
        QVERIFY(slider.rangeDraggingEnabled());

        QSignalSpy spyEnabled(&slider, &RangeSlider::rangeDraggingEnabledChanged);
        slider.setRangeDraggingEnabled(false);
        QCOMPARE(spyEnabled.count(), 1);
        QVERIFY(!slider.rangeDraggingEnabled());

        slider.setRangeDraggingEnabled(true);
        QCOMPARE(spyEnabled.count(), 2);
        QVERIFY(slider.rangeDraggingEnabled());

        // Setting identical value must not emit a duplicate signal
        slider.setRangeDraggingEnabled(true);
        QCOMPARE(spyEnabled.count(), 2);

        slider.setValues(2.0, 6.0);
        slider.show();
        QVERIFY(QTest::qWaitForWindowExposed(&slider));

        QSignalSpy spyFirstMoved(&slider, &RangeSlider::firstMoved);
        QSignalSpy spySecondMoved(&slider, &RangeSlider::secondMoved);

        const QPoint insideSpan(static_cast<int>(slider.width() * 0.4), slider.height() / 2);
        const QPoint dragRight(static_cast<int>(slider.width() * 0.55), slider.height() / 2);

        QTest::mousePress(&slider, Qt::LeftButton, Qt::NoModifier, insideSpan);
        QTest::mouseMove(&slider, dragRight);
        QTest::mouseRelease(&slider, Qt::LeftButton, Qt::NoModifier, dragRight);

        // Both handles shift right while preserving the exact 4.0 interval span
        QCOMPARE(slider.effectiveSecondValue() - slider.effectiveFirstValue(), 4.0);
        QVERIFY(slider.effectiveFirstValue() > 2.0);
        QVERIFY(slider.effectiveSecondValue() > 6.0);
        QVERIFY(spyFirstMoved.count() >= 1);
        QVERIFY(spySecondMoved.count() >= 1);

        // Dragging past upper bound clamps at 10.0 without compressing the span
        const QPoint farRight(slider.width() + 60, slider.height() / 2);
        QTest::mousePress(&slider, Qt::LeftButton, Qt::NoModifier, dragRight);
        QTest::mouseMove(&slider, farRight);
        QTest::mouseRelease(&slider, Qt::LeftButton, Qt::NoModifier, farRight);

        QCOMPARE(slider.effectiveSecondValue(), 10.0);
        QCOMPARE(slider.effectiveFirstValue(), 6.0);

        // Dragging past lower bound clamps at 0.0 without compressing the span
        const QPoint nearUpperSpan(static_cast<int>(slider.width() * 0.8), slider.height() / 2);
        const QPoint farLeft(-60, slider.height() / 2);
        QTest::mousePress(&slider, Qt::LeftButton, Qt::NoModifier, nearUpperSpan);
        QTest::mouseMove(&slider, farLeft);
        QTest::mouseRelease(&slider, Qt::LeftButton, Qt::NoModifier, farLeft);

        QCOMPARE(slider.effectiveFirstValue(), 0.0);
        QCOMPARE(slider.effectiveSecondValue(), 4.0);
    }

    void testRangeDraggingWithSnapAndDeferredLiveFalse()
    {
        RangeSlider slider(Qt::Horizontal);
        slider.resize(220, 30);
        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setStepSize(2.0);
        slider.setRangeDraggingEnabled(true);
        slider.setSnapMode(RangeSlider::SnapMode::SnapAlways);
        slider.setLive(true);
        slider.setValues(2.0, 6.0);
        slider.show();
        QVERIFY(QTest::qWaitForWindowExposed(&slider));

        const QPoint insideSpan(static_cast<int>(slider.width() * 0.4), slider.height() / 2);
        const QPoint stepRight(static_cast<int>(slider.width() * 0.62), slider.height() / 2);

        QTest::mousePress(&slider, Qt::LeftButton, Qt::NoModifier, insideSpan);
        QTest::mouseMove(&slider, stepRight);
        QTest::mouseRelease(&slider, Qt::LeftButton, Qt::NoModifier, stepRight);

        QCOMPARE(slider.effectiveFirstValue(), 4.0);
        QCOMPARE(slider.effectiveSecondValue(), 8.0);

        // Switch to SnapOnRelease + live = false
        slider.setSnapMode(RangeSlider::SnapMode::SnapOnRelease);
        slider.setLive(false);

        QSignalSpy spyFirstChanged(&slider, &RangeSlider::firstValueChanged);
        QSignalSpy spySecondChanged(&slider, &RangeSlider::secondValueChanged);

        const QPoint spanCenter(static_cast<int>(slider.width() * 0.6), slider.height() / 2);
        const QPoint dragBack(static_cast<int>(slider.width() * 0.38), slider.height() / 2);

        QTest::mousePress(&slider, Qt::LeftButton, Qt::NoModifier, spanCenter);
        QTest::mouseMove(&slider, dragBack);
        // Logical values and signals remain deferred during drag
        QCOMPARE(slider.effectiveFirstValue(), 4.0);
        QCOMPARE(slider.effectiveSecondValue(), 8.0);
        QCOMPARE(spyFirstChanged.count(), 0);
        QCOMPARE(spySecondChanged.count(), 0);

        QTest::mouseRelease(&slider, Qt::LeftButton, Qt::NoModifier, dragBack);
        QCOMPARE(slider.effectiveFirstValue(), 2.0);
        QCOMPARE(slider.effectiveSecondValue(), 6.0);
        QCOMPARE(spyFirstChanged.count(), 1);
        QCOMPARE(spySecondChanged.count(), 1);
    }

    void testRangeDraggingOutsideSpanStillMovesNearestHandle()
    {
        RangeSlider slider(Qt::Horizontal);
        slider.resize(220, 30);
        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setRangeDraggingEnabled(true);
        slider.setValues(3.0, 5.0);
        slider.show();
        QVERIFY(QTest::qWaitForWindowExposed(&slider));

        // Click at 85% (outside [3.0, 5.0]) must move secondValue, not shift the whole range
        const QPoint outsideRight(static_cast<int>(slider.width() * 0.85), slider.height() / 2);
        QTest::mouseClick(&slider, Qt::LeftButton, Qt::NoModifier, outsideRight);

        QCOMPARE(slider.effectiveFirstValue(), 3.0);
        QVERIFY(slider.effectiveSecondValue() > 5.0);
    }

    void testGlobalApplicationStylesheetInheritance()
    {
        qApp->setStyleSheet(R"(
        QWidget { color: palette(text); }
        RangeSlider {
            qproperty-subPageColor: #347fca;
            qproperty-grooveThickness: 7;
        }
    )");

        RangeSlider slider;
        slider.show();
        QVERIFY(QTest::qWaitForWindowExposed(&slider));

        QCOMPARE(slider.subPageColor(), QColor("#347fca"));
        QCOMPARE(slider.grooveThickness(), 7);

        // Reset global stylesheet so subsequent tests remain unaffected
        qApp->setStyleSheet(QString());
    }
};

QTEST_MAIN(TestRangeSlider)
#include "test_range_slider.moc"
