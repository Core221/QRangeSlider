#include <QApplication>
#include <QtTest>

#include "range_slider.hpp"
#include "range_slider_style.hpp"

class TestRangeSlider : public QObject {
    Q_OBJECT

  private slots:
    void initTestCase() {
        if (!qobject_cast<RangeSliderStyle *>(QApplication::style())) {
            QApplication::setStyle(new RangeSliderStyle());
        }
    }

    void testClampingAndCrossing() {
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

        // Deaktivieren von Crossing sortiert die Werte automatisch zurück
        slider.setCrossingEnabled(false);
        QVERIFY(!slider.handlesCrossed());
        QCOMPARE(slider.firstValue(), 40.0);
        QCOMPARE(slider.secondValue(), 85.0);
    }

    void testInvertedRangeAndMirrored() {
        RangeSlider slider;
        slider.setFrom(100.0);
        slider.setTo(0.0);
        slider.setValues(80.0, 20.0);

        QCOMPARE(slider.effectiveFirstValue(), 80.0);
        QCOMPARE(slider.effectiveSecondValue(), 20.0);

        // Bei from > to ist 80 das logische Minimum, daher blockiert firstValue bei 20
        slider.setFirstValue(10.0);
        QCOMPARE(slider.firstValue(), 20.0);

        slider.setMirrored(true);
        QVERIFY(slider.mirrored());
    }

    void testSnapModesAndLive() {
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

        QSignalSpy spyFirst(&slider, &RangeSlider::firstMoved);

        const QPoint handle1Pos(static_cast<int>(slider.width() * 0.2), slider.height() / 2);
        const QPoint midTarget(static_cast<int>(slider.width() * 0.48), slider.height() / 2);

        QTest::mousePress(&slider, Qt::LeftButton, Qt::NoModifier, handle1Pos);
        QTest::mouseMove(&slider, midTarget);
        QCOMPARE(spyFirst.count(), 0);

        // Erst beim Loslassen rastet SnapOnRelease auf 4.0 ein und feuert firstMoved
        QTest::mouseRelease(&slider, Qt::LeftButton, Qt::NoModifier, midTarget);
        QCOMPARE(spyFirst.count(), 1);
        QCOMPARE(slider.effectiveFirstValue(), 4.0);
    }
    void testOverlappingHandles() {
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

    void testGrooveClick() {
        RangeSlider slider(Qt::Horizontal);
        slider.resize(220, 30);
        slider.setFrom(0.0);
        slider.setTo(10.0);
        slider.setValues(1.0, 9.0);
        slider.show();
        QVERIFY(QTest::qWaitForWindowExposed(&slider));

        // Klick nahe Handle 2 (bei ~75%) bewegt Handle 2 statt Handle 1
        const QPoint rightGroove(static_cast<int>(slider.width() * 0.75), slider.height() / 2);
        QTest::mouseClick(&slider, Qt::LeftButton, Qt::NoModifier, rightGroove);

        QCOMPARE(slider.effectiveFirstValue(), 1.0);
        QVERIFY(slider.effectiveSecondValue() < 8.5);
    }

    void testKeyboardWheelAndVertical() {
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

        // Weiteres Hochdrehen per Mausrad muss bei 5.0 blockieren
        QWheelEvent wheelUp(QPointF(10, 10), QPointF(10, 10), QPoint(0, 0), QPoint(0, 120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
        QCoreApplication::sendEvent(&slider, &wheelUp);
        QCoreApplication::sendEvent(&slider, &wheelUp);

        QCOMPARE(slider.effectiveFirstValue(), 5.0);
        QCOMPARE(slider.effectiveSecondValue(), 5.0);

        QTest::keyClick(&slider, Qt::Key_Home);
        QCOMPARE(slider.effectiveFirstValue(), 0.0);

        QTest::keyClick(&slider, Qt::Key_End);
        QCOMPARE(slider.effectiveFirstValue(), 5.0);
    }
};

QTEST_MAIN(TestRangeSlider)
#include "test_range_slider.moc"
