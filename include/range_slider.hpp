#pragma once

#include <QApplication>
#include <QHoverEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QRegion>
#include <QSlider>
#include <QStyleHints>
#include <QStyleOptionSlider>
#include <QWidget>

#include <algorithm>
#include <cmath>

#include "range_slider_style.hpp"

struct RangeHandle
{
    bool hovered = false;
    bool pressed = false;
    double position = 0.0;
    double value = 0.0;
    double visualPosition = 0.0;
};

class RangeSlider : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(
        Qt::Orientation orientation READ orientation WRITE setOrientation NOTIFY orientationChanged)
    Q_PROPERTY(bool vertical READ vertical STORED false)
    Q_PROPERTY(bool horizontal READ horizontal STORED false)
    Q_PROPERTY(
        double touchDragThreshold READ touchDragThreshold WRITE setTouchDragThreshold NOTIFY
            touchDragThresholdChanged)
    Q_PROPERTY(
        bool crossingEnabled READ crossingEnabled WRITE setCrossingEnabled NOTIFY
            crossingEnabledChanged)
    Q_PROPERTY(bool handlesCrossed READ handlesCrossed NOTIFY handlesCrossedChanged)
    Q_PROPERTY(bool mirrored READ mirrored WRITE setMirrored NOTIFY mirroredChanged)
    Q_PROPERTY(double from READ from WRITE setFrom NOTIFY fromChanged)
    Q_PROPERTY(double to READ to WRITE setTo NOTIFY toChanged)
    Q_PROPERTY(double firstValue READ firstValue WRITE setFirstValue NOTIFY firstValueChanged)
    Q_PROPERTY(double secondValue READ secondValue WRITE setSecondValue NOTIFY secondValueChanged)
    Q_PROPERTY(double effectiveFirstValue READ effectiveFirstValue STORED false)
    Q_PROPERTY(double effectiveSecondValue READ effectiveSecondValue STORED false)
    Q_PROPERTY(bool live READ live WRITE setLive NOTIFY liveChanged)
    Q_PROPERTY(SnapMode snapMode READ snapMode WRITE setSnapMode NOTIFY snapModeChanged)
    Q_PROPERTY(double stepSize READ stepSize WRITE setStepSize NOTIFY stepSizeChanged)

    Q_PROPERTY(QColor trackColor READ trackColor WRITE setTrackColor)
    Q_PROPERTY(QColor remainderColor READ remainderColor WRITE setRemainderColor)
    Q_PROPERTY(
        QColor backgroundColorEnabled READ backgroundColorEnabled WRITE setBackgroundColorEnabled)
    Q_PROPERTY(
        QColor backgroundColorDisabled READ backgroundColorDisabled WRITE setBackgroundColorDisabled)

    Q_PROPERTY(QColor handleColor READ handleColor WRITE setHandleColor)
    Q_PROPERTY(QColor handleBorderColor READ handleBorderColor WRITE setHandleBorderColor)
    Q_PROPERTY(QColor handleHoverColor READ handleHoverColor WRITE setHandleHoverColor)
    Q_PROPERTY(
        QColor handleHoverBorderColor READ handleHoverBorderColor WRITE setHandleHoverBorderColor)
    Q_PROPERTY(QColor handlePressedColor READ handlePressedColor WRITE setHandlePressedColor)
    Q_PROPERTY(
        QColor handlePressedBorderColor READ handlePressedBorderColor WRITE
            setHandlePressedBorderColor)

    Q_PROPERTY(int trackHeight READ trackHeight WRITE setTrackHeight)
    Q_PROPERTY(int trackRadius READ trackRadius WRITE setTrackRadius)
    Q_PROPERTY(int handleSize READ handleSize WRITE setHandleSize)
    Q_PROPERTY(int handleRadius READ handleRadius WRITE setHandleRadius)

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void initRangeStyleOption(QStyleOptionRangeSlider *opt) const;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

public:
    enum class SnapMode { NoSnap, SnapAlways, SnapOnRelease };
    Q_ENUM(SnapMode)

    explicit RangeSlider(QWidget *parent = nullptr);
    explicit RangeSlider(Qt::Orientation orientation, QWidget *parent = nullptr);

    bool crossingEnabled() const;
    void setCrossingEnabled(bool enabled);

    bool handlesCrossed() const;

    double firstValue() const;
    void setFirstValue(double value);

    double secondValue() const;
    void setSecondValue(double value);

    double effectiveFirstValue() const;
    double effectiveSecondValue() const;

    bool mirrored() const;
    void setMirrored(bool enable);

    double from() const;
    void setFrom(double value);

    double to() const;
    void setTo(double value);

    bool horizontal() const;
    bool vertical() const;

    bool live() const;
    void setLive(bool value);

    Qt::Orientation orientation() const;
    void setOrientation(Qt::Orientation orientation);

    SnapMode snapMode() const;
    void setSnapMode(SnapMode mode);

    double stepSize() const;
    void setStepSize(double value);

    double touchDragThreshold() const;
    void setTouchDragThreshold(double threshold);

    void firstDecrease();
    void firstIncrease();

    void secondDecrease();
    void secondIncrease();

    void setValues(double firstValue, double secondValue, bool emitSignals = true);
    double valueAt(double position) const;
    double positionAt(double value) const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

    QColor trackColor() const;
    void setTrackColor(const QColor &c);

    QColor remainderColor() const;
    void setRemainderColor(const QColor &c);

    QColor backgroundColorEnabled() const;
    void setBackgroundColorEnabled(const QColor &c);

    QColor backgroundColorDisabled() const;
    void setBackgroundColorDisabled(const QColor &c);

    QColor handleColor() const;
    void setHandleColor(const QColor &c);

    QColor handleBorderColor() const;
    void setHandleBorderColor(const QColor &c);

    QColor handleHoverColor() const;
    void setHandleHoverColor(const QColor &c);

    QColor handleHoverBorderColor() const;
    void setHandleHoverBorderColor(const QColor &c);

    QColor handlePressedColor() const;
    void setHandlePressedColor(const QColor &c);

    QColor handlePressedBorderColor() const;
    void setHandlePressedBorderColor(const QColor &c);

    int trackHeight() const;
    void setTrackHeight(int h);

    int trackRadius() const;
    void setTrackRadius(int r);

    int handleSize() const;
    void setHandleSize(int s);

    int handleRadius() const;
    void setHandleRadius(int r);

private:
    RangeHandle first_;
    RangeHandle second_;
    Qt::Orientation orientation_ = Qt::Horizontal;

    HandleOnlySliderStyle *handleStyle_ = nullptr;
    QSlider *firstSlider_ = nullptr;
    QSlider *secondSlider_ = nullptr;

    bool crossingEnabled_ = false;
    bool handlesCrossed_ = false;
    bool mirrored_ = false;

    double from_ = 0.0;
    double to_ = 1.0;

    bool live_ = true;
    SnapMode snapMode_ = SnapMode::NoSnap;
    double stepSize_ = 0.0;
    double touchDragThreshold_ = 0.0;

    QColor trackColor_;
    QColor remainderColor_;
    QColor backgroundColorEnabled_;
    QColor backgroundColorDisabled_;
    QColor handleColor_;
    QColor handleBorderColor_;
    QColor handleHoverColor_;
    QColor handleHoverBorderColor_;
    QColor handlePressedColor_;
    QColor handlePressedBorderColor_;

    int trackHeight_ = -1;
    int trackRadius_ = -1;
    int handleSize_ = -1;
    int handleRadius_ = -1;

    bool firstHandleActive_ = true;

    void setHandlesCrossed(bool crossed);
    bool hasCustomQss() const;
    void syncSingleNativeSlider(QSlider *slider, const RangeHandle &handle);
    void syncNativeSliders();
    QSize calculateSizeHint(int defaultLength) const;
    void updateNativeHover(QSlider *slider, bool hovered, const QRect &handleRect);
    void updateNativePress(QSlider *slider, bool pressed, const QRect &handleRect);

    double valueFromPoint(
        const QPoint &pos, const QStyleOptionRangeSlider &opt, const QRect &handleRect) const;
    double applySnap(double value) const;
    double resolveGrooveTarget(double currentVal, double clickedVal, bool jumpDirectly) const;
    void setHandlePressed(bool isFirst, bool pressed, const QRect &handleRect);

signals:
    void firstMoved();
    void secondMoved();

    void firstValueChanged(double value);
    void secondValueChanged(double value);

    void crossingEnabledChanged(bool enabled);
    void handlesCrossedChanged(bool crossed);
    void mirroredChanged(bool mirrored);

    void fromChanged(double from);
    void toChanged(double to);
    void liveChanged(bool live);

    void orientationChanged(Qt::Orientation orientation);
    void snapModeChanged(SnapMode mode);
    void stepSizeChanged(double stepSize);
    void touchDragThresholdChanged(double threshold);
};
