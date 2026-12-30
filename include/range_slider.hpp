#pragma once

#include <QApplication>
#include <QHoverEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QRegion>
#include <QSlider>
#include <QStyleOptionSlider>
#include <QWidget>

#include <algorithm>
#include <cmath>

#include "range_slider_style.hpp"

/**
 * @brief Internal state container for a single handle of a RangeSlider.
 */
struct RangeHandle
{
    bool hovered = false;
    bool pressed = false;
    double position = 0.0;
    double value = 0.0;
    double visualPosition = 0.0;
};

/**
 * @brief Dual-handle range slider widget supporting native OS rendering and custom QSS styling.
 *
 * Allows selecting a continuous or stepped interval `[firstValue, secondValue]` between
 * `from` and `to`. Supports horizontal and vertical orientations, value mirroring,
 * optional handle crossing, keyboard/wheel navigation, deferred (`live = false`) updates,
 * and independent QSS customization of the groove, active span, and handles.
 */
class RangeSlider : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(
        Qt::Orientation orientation READ orientation WRITE setOrientation NOTIFY orientationChanged)
    Q_PROPERTY(bool vertical READ vertical STORED false)
    Q_PROPERTY(bool horizontal READ horizontal STORED false)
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
    Q_PROPERTY(
        double touchDragThreshold READ touchDragThreshold WRITE setTouchDragThreshold NOTIFY
            touchDragThresholdChanged)
    Q_PROPERTY(
        bool rangeDraggingEnabled READ rangeDraggingEnabled WRITE setRangeDraggingEnabled NOTIFY
            rangeDraggingEnabledChanged)

    // Groove / Sub-Page / Add-Page QSS Properties
    Q_PROPERTY(QColor grooveColor READ grooveColor WRITE setGrooveColor)
    Q_PROPERTY(QColor addPageColor READ addPageColor WRITE setAddPageColor)
    Q_PROPERTY(QColor subPageColor READ subPageColor WRITE setSubPageColor)
    Q_PROPERTY(QColor subPageDisabledColor READ subPageDisabledColor WRITE setSubPageDisabledColor)
    Q_PROPERTY(int grooveThickness READ grooveThickness WRITE setGrooveThickness)
    Q_PROPERTY(int grooveRadius READ grooveRadius WRITE setGrooveRadius)

    // Handle QSS Properties
    Q_PROPERTY(QColor handleColor READ handleColor WRITE setHandleColor)
    Q_PROPERTY(QColor handleBorderColor READ handleBorderColor WRITE setHandleBorderColor)
    Q_PROPERTY(QColor handleHoverColor READ handleHoverColor WRITE setHandleHoverColor)
    Q_PROPERTY(
        QColor handleHoverBorderColor READ handleHoverBorderColor WRITE setHandleHoverBorderColor)
    Q_PROPERTY(QColor handlePressedColor READ handlePressedColor WRITE setHandlePressedColor)
    Q_PROPERTY(
        QColor handlePressedBorderColor READ handlePressedBorderColor WRITE
            setHandlePressedBorderColor)
    Q_PROPERTY(QColor handleDisabledColor READ handleDisabledColor WRITE setHandleDisabledColor)
    Q_PROPERTY(int handleSize READ handleSize WRITE setHandleSize)
    Q_PROPERTY(int handleRadius READ handleRadius WRITE setHandleRadius)
    Q_PROPERTY(int handleBorderWidth READ handleBorderWidth WRITE setHandleBorderWidth)

    Q_PROPERTY(
        QSlider::TickPosition tickPosition READ tickPosition WRITE setTickPosition NOTIFY
            tickPositionChanged)
    Q_PROPERTY(double tickInterval READ tickInterval WRITE setTickInterval NOTIFY tickIntervalChanged)

    // Tickmark QSS Properties
    Q_PROPERTY(QColor tickColor READ tickColor WRITE setTickColor)
    Q_PROPERTY(int tickLength READ tickLength WRITE setTickLength)
    Q_PROPERTY(int tickOffset READ tickOffset WRITE setTickOffset)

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
    void showEvent(QShowEvent *event) override;

public:
    /**
     * @brief Defines when values snap to multiples of `stepSize`.
     */
    enum class SnapMode {
        NoSnap,       ///< Continuous movement without snapping.
        SnapAlways,   ///< Snaps continuously while dragging or clicking.
        SnapOnRelease ///< Snaps only when the pointer button is released.
    };
    Q_ENUM(SnapMode)

    explicit RangeSlider(QWidget *parent = nullptr);
    explicit RangeSlider(Qt::Orientation orientation, QWidget *parent = nullptr);

    bool crossingEnabled() const;
    void setCrossingEnabled(bool enabled);

    bool rangeDraggingEnabled() const;
    void setRangeDraggingEnabled(bool enabled);

    bool handlesCrossed() const;

    double firstValue() const;
    void setFirstValue(double value);

    double secondValue() const;
    void setSecondValue(double value);

    /** @brief Returns the lower logical bound of the active range regardless of crossing. */
    double effectiveFirstValue() const;

    /** @brief Returns the upper logical bound of the active range regardless of crossing. */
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

    double touchDragThreshold() const;
    void setTouchDragThreshold(double threshold);

    Qt::Orientation orientation() const;
    void setOrientation(Qt::Orientation orientation);

    SnapMode snapMode() const;
    void setSnapMode(SnapMode mode);

    double stepSize() const;
    void setStepSize(double value);

    void firstDecrease();
    void firstIncrease();

    void secondDecrease();
    void secondIncrease();

    void setValues(double firstValue, double secondValue, bool emitSignals = true);
    double valueAt(double position) const;
    double positionAt(double value) const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

    // Groove / Sub-Page / Add-Page QSS Accessors
    QColor grooveColor() const;
    void setGrooveColor(const QColor &c);

    QColor addPageColor() const;
    void setAddPageColor(const QColor &c);

    QColor subPageColor() const;
    void setSubPageColor(const QColor &c);

    QColor subPageDisabledColor() const;
    void setSubPageDisabledColor(const QColor &c);

    int grooveThickness() const;
    void setGrooveThickness(int thickness);

    int grooveRadius() const;
    void setGrooveRadius(int radius);

    // Handle QSS Accessors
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

    QColor handleDisabledColor() const;
    void setHandleDisabledColor(const QColor &c);

    int handleSize() const;
    void setHandleSize(int size);

    int handleRadius() const;
    void setHandleRadius(int radius);

    int handleBorderWidth() const;
    void setHandleBorderWidth(int width);

    void resetStyleProperties();

    QSlider::TickPosition tickPosition() const;
    void setTickPosition(QSlider::TickPosition position);

    double tickInterval() const;
    void setTickInterval(double interval);

    // Tickmark QSS Accessors
    QColor tickColor() const;
    void setTickColor(const QColor &c);

    int tickLength() const;
    void setTickLength(int length);

    int tickOffset() const;
    void setTickOffset(int offset);

private:
    static constexpr int kNativeSliderResolution = 10000;

    RangeHandle first_;
    RangeHandle second_;
    Qt::Orientation orientation_ = Qt::Horizontal;

    HandleOnlySliderStyle *handleStyle_ = nullptr;
    QSlider *firstSlider_ = nullptr;
    QSlider *secondSlider_ = nullptr;

    QSlider::TickPosition tickPosition_ = QSlider::NoTicks;
    double tickInterval_ = 0.0;
    QColor tickColor_;
    int tickLength_ = -1;
    int tickOffset_ = -1;

    bool crossingEnabled_ = false;
    bool rangeDraggingEnabled_ = true;
    bool rangeDragging_ = false;
    double rangeDragAnchor_ = 0.0;
    bool handlesCrossed_ = false;
    bool mirrored_ = false;
    bool blockDragMove_ = false;

    double from_ = 0.0;
    double to_ = 1.0;

    bool live_ = true;
    SnapMode snapMode_ = SnapMode::NoSnap;
    double stepSize_ = 0.0;

    double touchDragThreshold_ = 0.0;
    QPoint touchPressPos_;
    bool touchDragStarted_ = false;

    QColor grooveColor_;
    QColor addPageColor_;
    QColor subPageColor_;
    QColor subPageDisabledColor_;

    QColor handleColor_;
    QColor handleBorderColor_;
    QColor handleHoverColor_;
    QColor handleHoverBorderColor_;
    QColor handlePressedColor_;
    QColor handlePressedBorderColor_;
    QColor handleDisabledColor_;

    int grooveThickness_ = -1;
    int grooveRadius_ = -1;
    int handleSize_ = -1;
    int handleRadius_ = -1;
    int handleBorderWidth_ = -1;

    bool firstHandleActive_ = true;

    void setHandlesCrossed(bool crossed);
    QSize calculateSizeHint(int defaultLength) const;
    double valueFromPoint(
        const QPoint &pos, const QStyleOptionRangeSlider &opt, const QRect &handleRect) const;
    double applySnap(double value) const;
    double resolveGrooveTarget(double currentVal, double clickedVal, bool jumpDirectly) const;
    void setVisualDragValue(bool isFirst, double dragVal);
    void setHandlePressed(bool isFirst, bool pressed, const QRect &handleRect);
    void updateHoverState(const QPoint &pos, const QStyleOptionRangeSlider &opt);

    bool hasCustomHandleQss() const;
    void syncSingleNativeSlider(QSlider *slider, const RangeHandle &handle);
    void syncNativeSliders();
    void updateNativeHover(QSlider *slider, bool hovered, const QRect &handleRect);
    void updateNativePress(QSlider *slider, bool pressed, const QRect &handleRect);

    template<typename T>
    void setStyleProperty(T &member, const T &value, bool affectsGeometry = false);

signals:
    void firstMoved();
    void secondMoved();

    void firstValueChanged(double value);
    void secondValueChanged(double value);

    void crossingEnabledChanged(bool enabled);
    void rangeDraggingEnabledChanged(bool enabled);
    void handlesCrossedChanged(bool crossed);
    void mirroredChanged(bool mirrored);

    void fromChanged(double from);
    void toChanged(double to);
    void liveChanged(bool live);
    void touchDragThresholdChanged(double threshold);

    void orientationChanged(Qt::Orientation orientation);
    void snapModeChanged(SnapMode mode);
    void stepSizeChanged(double stepSize);

    void tickPositionChanged(QSlider::TickPosition position);
    void tickIntervalChanged(double interval);
};
