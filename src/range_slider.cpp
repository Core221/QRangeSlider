#include "range_slider.hpp"
#include <QStyleHints>

/**
 * @brief Constructs a horizontal RangeSlider with default bounds `[0.0, 1.0]`.
 *
 * @param parent Optional parent widget.
 */
RangeSlider::RangeSlider(QWidget *parent)
    : RangeSlider(Qt::Horizontal, parent)
{}

/**
 * @brief Constructs a RangeSlider with the specified orientation and default bounds `[0.0, 1.0]`.
 *
 * Initializes the custom RangeSliderStyle, creates the two internal HandleOnlySliderStyle
 * helper QSliders for native handle rendering, configures size policies, and sets initial
 * values to `0.0` and `1.0`.
 *
 * @param orientation Initial slider orientation (`Qt::Horizontal` or `Qt::Vertical`).
 * @param parent      Optional parent widget.
 */
RangeSlider::RangeSlider(Qt::Orientation orientation, QWidget *parent)
    : QWidget(parent)
    , orientation_(orientation)
    , touchDragThreshold_(QApplication::styleHints()->startDragDistance())
{
    auto *sliderStyle = new RangeSliderStyle();
    sliderStyle->setParent(this);
    setStyle(sliderStyle);

    // Create invisible native helper sliders to render OS-specific handle visuals and animations.
    handleStyle_ = new HandleOnlySliderStyle();
    firstSlider_ = new QSlider(orientation, this);
    secondSlider_ = new QSlider(orientation, this);
    handleStyle_->setParent(firstSlider_);

    for (QSlider *s : {firstSlider_, secondSlider_}) {
        s->setStyle(handleStyle_);
        s->setRange(0, kNativeSliderResolution);
        s->setFocusPolicy(Qt::NoFocus);
        s->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    }

    if (orientation_ == Qt::Horizontal) {
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    } else {
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    }

    setValues(0.0, 1.0);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
}

/**
 * @brief Checks whether any custom QSS handle property is currently active.
 *
 * @return True if handles are rendered via custom QSS; false if native helper sliders are used.
 */
bool RangeSlider::hasCustomHandleQss() const
{
    QStyleOptionRangeSlider opt;
    initRangeStyleOption(&opt);
    return opt.hasCustomHandle();
}

/**
 * @brief Synchronizes an internal helper QSlider with a logical RangeHandle state.
 *
 * Keeps the helper slider at `QSlider::NoTicks` so the platform style never paints
 * unmasked tick backgrounds, offsets its geometry when top/left tickmarks are active,
 * and masks the widget down to the native handle bounds.
 *
 * @param slider Target internal helper QSlider (`firstSlider_` or `secondSlider_`).
 * @param handle Logical handle state to mirror.
 */
void RangeSlider::syncSingleNativeSlider(QSlider *slider, const RangeHandle &handle)
{
    slider->setOrientation(orientation_);
    slider->setEnabled(isEnabled());
    slider->setTickPosition(QSlider::NoTicks);

    // Offset helper geometry when tickmarks reserve space on either side of the track.
    const bool hasTopLeftTicks
        = (tickPosition_ == QSlider::TicksAbove || tickPosition_ == QSlider::TicksBothSides);
    const bool hasBottomRightTicks
        = (tickPosition_ == QSlider::TicksBelow || tickPosition_ == QSlider::TicksBothSides);

    int topLeftPad = 0;
    int bottomRightPad = 0;
    if (hasTopLeftTicks || hasBottomRightTicks) {
        const int offset
            = (tickOffset_ >= 0)
                  ? tickOffset_
                  : style()->pixelMetric(QStyle::PM_SliderTickmarkOffset, nullptr, this);
        const int length = (tickLength_ > 0) ? tickLength_ : std::max(4, offset - 1);
        const int tickSpace = offset + length;
        if (hasTopLeftTicks) {
            topLeftPad = tickSpace;
        }
        if (hasBottomRightTicks) {
            bottomRightPad = tickSpace;
        }
    }

    if (orientation_ == Qt::Horizontal) {
        slider->setGeometry(rect().adjusted(0, topLeftPad, 0, -bottomRightPad));
    } else {
        slider->setGeometry(rect().adjusted(topLeftPad, 0, -bottomRightPad, 0));
    }

    {
        QSignalBlocker blocker(slider);
        slider->setSliderPosition(
            qRound(std::clamp(handle.visualPosition, 0.0, 1.0) * slider->maximum()));
        slider->setSliderDown(handle.pressed);
    }

    // Query exact native handle rectangle to mask out the rest of the helper widget.
    QStyleOptionSlider opt;
    opt.initFrom(slider);
    opt.orientation = slider->orientation();
    opt.upsideDown = (slider->orientation() == Qt::Vertical);
    opt.rect = slider->rect();
    opt.minimum = slider->minimum();
    opt.maximum = slider->maximum();
    opt.sliderPosition = slider->sliderPosition();

    constexpr int kMaskMargin = 2;
    const QRect handleRect
        = slider->style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle, slider);
    slider->setMask(
        QRegion(handleRect.adjusted(-kMaskMargin, -kMaskMargin, kMaskMargin, kMaskMargin)));
}

/**
 * @brief Synchronizes both internal native helper sliders and updates their stacking order.
 *
 * Keeps `firstSlider_` sized to the widget bounds as a reference for style queries,
 * hides both helper sliders when custom QSS handles are active, and raises the actively
 * pressed or last-selected handle above the other.
 */
void RangeSlider::syncNativeSliders()
{
    if (!firstSlider_ || !secondSlider_) {
        return;
    }

    // Always keep firstSlider_ geometry in sync so it serves as an exact native reference.
    firstSlider_->setOrientation(orientation_);
    firstSlider_->setGeometry(rect());
    firstSlider_->setTickPosition(QSlider::NoTicks);

    if (hasCustomHandleQss()) {
        firstSlider_->hide();
        secondSlider_->hide();
        return;
    }

    firstSlider_->show();
    secondSlider_->show();

    syncSingleNativeSlider(firstSlider_, first_);
    syncSingleNativeSlider(secondSlider_, second_);

    if (first_.pressed || (!second_.pressed && firstHandleActive_)) {
        firstSlider_->raise();
    } else {
        secondSlider_->raise();
    }
}

/**
 * @brief Forwards synthetic hover enter/move or leave events to a native helper QSlider.
 *
 * @param slider     Target internal helper QSlider.
 * @param hovered    True if the cursor entered or moved over the handle; false on leave.
 * @param handleRect Bounding rectangle of the handle in widget coordinates.
 */
void RangeSlider::updateNativeHover(QSlider *slider, bool hovered, const QRect &handleRect)
{
    if (!slider || hasCustomHandleQss()) {
        return;
    }

    const QPointF center = slider->mapFromParent(handleRect.center());
    const QPointF outside(-20.0, -20.0);
    if (hovered) {
        QHoverEvent enter(QEvent::HoverEnter, center, center, outside);
        QCoreApplication::sendEvent(slider, &enter);
        QHoverEvent move(QEvent::HoverMove, center, center, center);
        QCoreApplication::sendEvent(slider, &move);
    } else {
        QHoverEvent leave(QEvent::HoverLeave, outside, outside, center);
        QCoreApplication::sendEvent(slider, &leave);
    }
}

/**
 * @brief Forwards synthetic mouse press or release events to a native helper QSlider.
 *
 * Triggers platform-specific press/release visual feedback on the helper handle.
 *
 * @param slider     Target internal helper QSlider.
 * @param pressed    True on button press; false on button release.
 * @param handleRect Bounding rectangle of the handle in widget coordinates.
 */
void RangeSlider::updateNativePress(QSlider *slider, bool pressed, const QRect &handleRect)
{
    if (!slider || hasCustomHandleQss()) {
        return;
    }

    const QEvent::Type type = pressed ? QEvent::MouseButtonPress : QEvent::MouseButtonRelease;
    const Qt::MouseButtons buttons = pressed ? Qt::LeftButton : Qt::NoButton;
    const QPointF center = slider->mapFromParent(handleRect.center());

    QMouseEvent event(type, center, center, Qt::LeftButton, buttons, Qt::NoModifier);
    QCoreApplication::sendEvent(slider, &event);
}

/**
 * @brief Populates a QStyleOptionRangeSlider with the current state, metrics, and QSS properties.
 *
 * @param opt Pointer to the style option structure to populate.
 */
void RangeSlider::initRangeStyleOption(QStyleOptionRangeSlider *opt) const
{
    opt->initFrom(this);
    opt->subControls = QStyleOptionRangeSlider::SC_All;
    opt->orientation = orientation_;
    opt->firstVisualPosition = first_.visualPosition;
    opt->secondVisualPosition = second_.visualPosition;
    opt->firstHandleActive = firstHandleActive_;
    opt->firstHovered = first_.hovered;
    opt->firstPressed = first_.pressed;
    opt->secondHovered = second_.hovered;
    opt->secondPressed = second_.pressed;

    opt->grooveColor = grooveColor_;
    opt->addPageColor = addPageColor_;
    opt->subPageColor = subPageColor_;
    opt->subPageDisabledColor = subPageDisabledColor_;

    opt->handleColor = handleColor_;
    opt->handleBorderColor = handleBorderColor_;
    opt->handleHoverColor = handleHoverColor_;
    opt->handleHoverBorderColor = handleHoverBorderColor_;
    opt->handlePressedColor = handlePressedColor_;
    opt->handlePressedBorderColor = handlePressedBorderColor_;
    opt->handleDisabledColor = handleDisabledColor_;

    opt->grooveThickness = grooveThickness_;
    opt->grooveRadius = grooveRadius_;
    opt->handleSize = handleSize_;
    opt->handleRadius = handleRadius_;
    opt->handleBorderWidth = handleBorderWidth_;
    opt->referenceSlider = firstSlider_;

    opt->from = from_;
    opt->to = to_;
    opt->stepSize = stepSize_;
    opt->mirrored = mirrored_;
    opt->tickPosition = tickPosition_;
    opt->tickInterval = tickInterval_;
    opt->tickColor = tickColor_;
    opt->tickLength = tickLength_;
    opt->tickOffset = tickOffset_;
}
// ============================================================================
// Range, Orientation, Snap & Behavior Properties
// ============================================================================

bool RangeSlider::crossingEnabled() const
{
    return crossingEnabled_;
}

/**
 * @brief Enables or disables handle crossing.
 *
 * When disabling crossing while handles are currently crossed, swaps `firstValue` and
 * `secondValue` so the logical order remains valid without jumping visually.
 *
 * @param enabled True to allow handles to pass each other; false to clamp them against each other.
 */
void RangeSlider::setCrossingEnabled(bool enabled)
{
    if (crossingEnabled_ == enabled) {
        return;
    }

    double firstVal = first_.value;
    double secondVal = second_.value;

    if (!enabled && handlesCrossed_) {
        std::swap(firstVal, secondVal);
    }

    crossingEnabled_ = enabled;
    setValues(firstVal, secondVal);
    emit crossingEnabledChanged(enabled);
}

bool RangeSlider::rangeDraggingEnabled() const
{
    return rangeDraggingEnabled_;
}

void RangeSlider::setRangeDraggingEnabled(bool enabled)
{
    if (rangeDraggingEnabled_ == enabled) {
        return;
    }

    rangeDraggingEnabled_ = enabled;
    if (!enabled) {
        rangeDragging_ = false;
    }
    emit rangeDraggingEnabledChanged(enabled);
}

bool RangeSlider::handlesCrossed() const
{
    return handlesCrossed_;
}

void RangeSlider::setHandlesCrossed(bool crossed)
{
    if (handlesCrossed_ == crossed) {
        return;
    }

    handlesCrossed_ = crossed;
    emit handlesCrossedChanged(crossed);
}

double RangeSlider::firstValue() const
{
    return first_.value;
}

void RangeSlider::setFirstValue(double value)
{
    setValues(value, second_.value);
}

double RangeSlider::secondValue() const
{
    return second_.value;
}

void RangeSlider::setSecondValue(double value)
{
    setValues(first_.value, value);
}

double RangeSlider::effectiveFirstValue() const
{
    return !handlesCrossed_ ? first_.value : second_.value;
}

double RangeSlider::effectiveSecondValue() const
{
    return !handlesCrossed_ ? second_.value : first_.value;
}

bool RangeSlider::mirrored() const
{
    return mirrored_;
}

void RangeSlider::setMirrored(bool enable)
{
    if (mirrored_ == enable) {
        return;
    }

    mirrored_ = enable;
    setValues(first_.value, second_.value);
    emit mirroredChanged(enable);
}

double RangeSlider::from() const
{
    return from_;
}

void RangeSlider::setFrom(double value)
{
    if (!std::isfinite(value)) {
        return;
    }
    if (qFuzzyIsNull(from_ - value)) {
        return;
    }

    from_ = value;
    setValues(first_.value, second_.value);
    emit fromChanged(value);
}

double RangeSlider::to() const
{
    return to_;
}

void RangeSlider::setTo(double value)
{
    if (!std::isfinite(value)) {
        return;
    }
    if (qFuzzyIsNull(to_ - value)) {
        return;
    }

    to_ = value;
    setValues(first_.value, second_.value);
    emit toChanged(value);
}

bool RangeSlider::horizontal() const
{
    return orientation() == Qt::Horizontal;
}

bool RangeSlider::vertical() const
{
    return orientation() == Qt::Vertical;
}

bool RangeSlider::live() const
{
    return live_;
}

void RangeSlider::setLive(bool value)
{
    if (live_ == value) {
        return;
    }

    live_ = value;
    emit liveChanged(value);
}

Qt::Orientation RangeSlider::orientation() const
{
    return orientation_;
}

/**
 * @brief Sets the slider orientation and re-evaluates orientation-dependent QSS rules.
 *
 * @param orientation Target orientation (`Qt::Horizontal` or `Qt::Vertical`).
 */
void RangeSlider::setOrientation(Qt::Orientation orientation)
{
    if (orientation_ == orientation) {
        return;
    }

    orientation_ = orientation;
    if (orientation_ == Qt::Horizontal) {
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    } else {
        setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    }

    // Re-evaluate QSS rules such as RangeSlider[horizontal="true"] / [vertical="true"].
    style()->unpolish(this);
    style()->polish(this);

    syncNativeSliders();
    updateGeometry();
    update();
    emit orientationChanged(orientation);
}

RangeSlider::SnapMode RangeSlider::snapMode() const
{
    return snapMode_;
}

void RangeSlider::setSnapMode(SnapMode mode)
{
    if (snapMode_ == mode) {
        return;
    }
    snapMode_ = mode;
    emit snapModeChanged(snapMode_);
}

double RangeSlider::stepSize() const
{
    return stepSize_;
}

void RangeSlider::setStepSize(double value)
{
    if (!std::isfinite(value)) {
        return;
    }
    if (value < 0.0 || qFuzzyIsNull(stepSize_ - value)) {
        return;
    }

    stepSize_ = value;
    emit stepSizeChanged(value);
}

double RangeSlider::touchDragThreshold() const
{
    return touchDragThreshold_;
}

void RangeSlider::setTouchDragThreshold(double threshold)
{
    if (!std::isfinite(threshold)) {
        return;
    }
    if (qFuzzyIsNull(touchDragThreshold_ - threshold)) {
        return;
    }
    touchDragThreshold_ = threshold;
    emit touchDragThresholdChanged(threshold);
}

void RangeSlider::firstDecrease()
{
    const double step = stepSize_ > 0.0 ? stepSize_ : 0.1;
    setValues(first_.value - step, second_.value);
}

void RangeSlider::firstIncrease()
{
    const double step = stepSize_ > 0.0 ? stepSize_ : 0.1;
    setValues(first_.value + step, second_.value);
}

void RangeSlider::secondDecrease()
{
    const double step = stepSize_ > 0.0 ? stepSize_ : 0.1;
    setValues(first_.value, second_.value - step);
}

void RangeSlider::secondIncrease()
{
    const double step = stepSize_ > 0.0 ? stepSize_ : 0.1;
    setValues(first_.value, second_.value + step);
}
// ============================================================================
// Value & Position Mapping
// ============================================================================

/**
 * @brief Updates both handle values simultaneously, enforcing range bounds and crossing rules.
 *
 * Clamps `firstVal` and `secondVal` to `[min(from_, to_), max(from_, to_)]`, prevents
 * crossing when `crossingEnabled_` is false, recalculates normalized logical and visual
 * positions, synchronizes native helper sliders, and emits change signals if requested.
 *
 * @param firstVal    Desired value for the first handle.
 * @param secondVal   Desired value for the second handle.
 * @param emitSignals True to emit `firstValueChanged` / `secondValueChanged` on change.
 */
void RangeSlider::setValues(double firstVal, double secondVal, bool emitSignals)
{
    if (!std::isfinite(firstVal) || !std::isfinite(secondVal)) {
        return;
    }
    const double minimum = std::min(from_, to_);
    const double maximum = std::max(from_, to_);

    firstVal = std::clamp(firstVal, minimum, maximum);
    secondVal = std::clamp(secondVal, minimum, maximum);

    const bool isAscending = (from_ <= to_);
    const bool isCrossed = isAscending ? (firstVal > secondVal) : (firstVal < secondVal);

    if (!crossingEnabled_) {
        if (isCrossed) {
            const bool firstMoved = !qFuzzyIsNull(firstVal - first_.value);
            const bool secondMoved = !qFuzzyIsNull(secondVal - second_.value);

            if (secondMoved && !firstMoved) {
                secondVal = firstVal;
            } else {
                firstVal = secondVal;
            }
        }
        setHandlesCrossed(false);
    } else {
        setHandlesCrossed(isCrossed);
    }

    const bool emitFirst = !qFuzzyIsNull(firstVal - first_.value);
    const bool emitSecond = !qFuzzyIsNull(secondVal - second_.value);

    first_.value = firstVal;
    second_.value = secondVal;

    first_.position = positionAt(first_.value);
    second_.position = positionAt(second_.value);

    first_.visualPosition = mirrored_ ? (1.0 - first_.position) : first_.position;
    second_.visualPosition = mirrored_ ? (1.0 - second_.position) : second_.position;

    syncNativeSliders();
    update();

    if (emitSignals) {
        if (emitFirst) {
            emit firstValueChanged(first_.value);
        }
        if (emitSecond) {
            emit secondValueChanged(second_.value);
        }
    }
}

/**
 * @brief Converts a normalized logical position in `[0.0, 1.0]` to a value in `[from, to]`.
 *
 * @param position Normalized position along the logical range.
 * @return Corresponding value between `from_` and `to_`.
 */
double RangeSlider::valueAt(double position) const
{
    position = std::clamp(position, 0.0, 1.0);
    return from_ + position * (to_ - from_);
}

/**
 * @brief Converts a value in `[from, to]` to a normalized logical position in `[0.0, 1.0]`.
 *
 * @param value Value within the slider's range.
 * @return Normalized position (`0.0` if `from_ == to_`).
 */
double RangeSlider::positionAt(double value) const
{
    if (qFuzzyIsNull(from_ - to_)) {
        return 0.0;
    }
    return (value - from_) / (to_ - from_);
}

// ============================================================================
// Painting, Sizing & Layout Events
// ============================================================================

void RangeSlider::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    QStyleOptionRangeSlider opt;
    initRangeStyleOption(&opt);
    style()->drawComplexControl(RangeSliderStyle::CC_RangeSlider, &opt, &p, this);
}

void RangeSlider::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    syncNativeSliders();
}

void RangeSlider::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::ApplicationPaletteChange || event->type() == QEvent::StyleChange) {
        if (styleSheet().isEmpty() && qApp && !qApp->styleSheet().isEmpty()) {
            setStyleSheet(QStringLiteral("/* inherit app qss */"));
        }
        syncNativeSliders();
    } else if (event->type() == QEvent::EnabledChange) {
        syncNativeSliders();
    }
}

/**
 * @brief Delegates preferred or minimum widget size computation to `RangeSliderStyle::sizeFromContents`.
 *
 * @param defaultLength Preferred length along the main axis (`0` for `minimumSizeHint()`).
 * @return Calculated widget QSize in pixels.
 */
QSize RangeSlider::calculateSizeHint(int defaultLength) const
{
    ensurePolished();

    QStyleOptionRangeSlider opt;
    initRangeStyleOption(&opt);

    const QSize contents = (orientation_ == Qt::Horizontal) ? QSize(defaultLength, 0)
                                                            : QSize(0, defaultLength);
    return style()->sizeFromContents(RangeSliderStyle::CT_RangeSlider, &opt, contents, this);
}

QSize RangeSlider::sizeHint() const
{
    constexpr int kDefaultLength = 84;
    return calculateSizeHint(kDefaultLength);
}

QSize RangeSlider::minimumSizeHint() const
{
    return calculateSizeHint(0);
}

// ============================================================================
// Pointer, Keyboard & Wheel Interaction Helpers
// ============================================================================

/**
 * @brief Maps a widget-local pixel coordinate to a logical slider value.
 *
 * Accounts for handle travel padding at both ends of the groove, vertical orientation
 * inversion, and `mirrored_` direction.
 *
 * @param pos        Cursor position in widget coordinates.
 * @param opt        Populated RangeSlider style option.
 * @param handleRect Bounding rectangle of a handle (used for travel span calculation).
 * @return Corresponding value within `[from_, to_]`.
 */
double RangeSlider::valueFromPoint(
    const QPoint &pos, const QStyleOptionRangeSlider &opt, const QRect &handleRect) const
{
    const QRect groove = style()->subControlRect(
        RangeSliderStyle::CC_RangeSlider, &opt, QStyleOptionRangeSlider::SC_Groove, this);

    double visualPos = 0.0;
    if (orientation_ == Qt::Horizontal) {
        const int pad = handleRect.width() / 2;
        const int travel = groove.width() - handleRect.width();
        if (travel > 0) {
            visualPos = static_cast<double>(pos.x() - (groove.left() + pad)) / travel;
        }
    } else {
        const int pad = handleRect.height() / 2;
        const int travel = groove.height() - handleRect.height();
        if (travel > 0) {
            visualPos = static_cast<double>((groove.bottom() - pad) - pos.y()) / travel;
        }
    }

    visualPos = std::clamp(visualPos, 0.0, 1.0);
    const double logicalPos = mirrored_ ? (1.0 - visualPos) : visualPos;
    return valueAt(logicalPos);
}

/**
 * @brief Snaps a value to the nearest multiple of `stepSize_` relative to `from_` if snapping is enabled.
 *
 * @param value Raw value to snap.
 * @return Snapped value, or `value` unchanged if `SnapMode::NoSnap` or `stepSize_ <= 0`.
 */
double RangeSlider::applySnap(double value) const
{
    if (snapMode_ == SnapMode::NoSnap || stepSize_ <= 0.0) {
        return value;
    }
    return from_ + std::round((value - from_) / stepSize_) * stepSize_;
}

/**
 * @brief Computes the target value when the user clicks directly on the groove track.
 *
 * Jumps straight to `clickedVal` when `SH_Slider_AbsoluteSetButtons` matches, or steps
 * by a page increment (`10 * stepSize_` or 10% of the total range) otherwise.
 *
 * @param currentVal   Current value of the selected handle.
 * @param clickedVal   Logical value corresponding to the clicked point.
 * @param jumpDirectly True if the mouse button triggers an immediate jump.
 * @return Target value for the handle.
 */
double RangeSlider::resolveGrooveTarget(double currentVal, double clickedVal, bool jumpDirectly) const
{
    if (jumpDirectly) {
        return clickedVal;
    }

    const double pageStep = (stepSize_ > 0.0) ? (stepSize_ * 10.0) : (std::abs(to_ - from_) * 0.1);
    return (clickedVal > currentVal) ? std::min(clickedVal, currentVal + pageStep)
                                     : std::max(clickedVal, currentVal - pageStep);
}

/**
 * @brief Updates the pressed state, active focus handle, and native helper press animation for one handle.
 *
 * @param isFirst    True for the first handle; false for the second handle.
 * @param pressed    New pressed state.
 * @param handleRect Bounding rectangle of the handle in widget coordinates.
 */
void RangeSlider::setHandlePressed(bool isFirst, bool pressed, const QRect &handleRect)
{
    if (isFirst) {
        first_.pressed = pressed;
        firstHandleActive_ = true;
        updateNativePress(firstSlider_, pressed, handleRect);
    } else {
        second_.pressed = pressed;
        firstHandleActive_ = false;
        updateNativePress(secondSlider_, pressed, handleRect);
    }
}

/**
 * @brief Updates only the visual position of a handle during a non-live drag (`live_ == false`),
 *        leaving `first_.value` and `second_.value` unchanged until pointer release.
 */
void RangeSlider::setVisualDragValue(bool isFirst, double dragVal)
{
    const double minimum = std::min(from_, to_);
    const double maximum = std::max(from_, to_);
    dragVal = std::clamp(dragVal, minimum, maximum);

    const bool isAscending = (from_ <= to_);
    if (!crossingEnabled_) {
        if (isFirst) {
            dragVal = isAscending ? std::min(dragVal, second_.value)
                                  : std::max(dragVal, second_.value);
        } else {
            dragVal = isAscending ? std::max(dragVal, first_.value)
                                  : std::min(dragVal, first_.value);
        }
    }

    RangeHandle &target = isFirst ? first_ : second_;
    target.position = positionAt(dragVal);
    target.visualPosition = mirrored_ ? (1.0 - target.position) : target.position;

    syncNativeSliders();
    update();
}

/**
 * @brief Hit-tests the pointer position and synchronizes hover states for both handles.
 *
 * @param pos Cursor position in widget coordinates.
 * @param opt Populated RangeSlider style option.
 */
void RangeSlider::updateHoverState(const QPoint &pos, const QStyleOptionRangeSlider &opt)
{
    const auto hit
        = style()->hitTestComplexControl(RangeSliderStyle::CC_RangeSlider, &opt, pos, this);
    const bool h1 = (hit == QStyleOptionRangeSlider::SC_FirstHandle);
    const bool h2 = (hit == QStyleOptionRangeSlider::SC_SecondHandle);

    if (first_.hovered != h1) {
        first_.hovered = h1;
        const QRect r1 = style()->subControlRect(
            RangeSliderStyle::CC_RangeSlider, &opt, QStyleOptionRangeSlider::SC_FirstHandle, this);
        updateNativeHover(firstSlider_, h1, r1);
        update();
    }
    if (second_.hovered != h2) {
        second_.hovered = h2;
        const QRect r2 = style()->subControlRect(
            RangeSliderStyle::CC_RangeSlider, &opt, QStyleOptionRangeSlider::SC_SecondHandle, this);
        updateNativeHover(secondSlider_, h2, r2);
        update();
    }
}
void RangeSlider::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    QStyleOptionRangeSlider opt;
    initRangeStyleOption(&opt);

    const QPoint pos = event->position().toPoint();
    const QStyle::SubControl hit
        = style()->hitTestComplexControl(RangeSliderStyle::CC_RangeSlider, &opt, pos, this);
    const QRect r1 = style()->subControlRect(
        RangeSliderStyle::CC_RangeSlider, &opt, QStyleOptionRangeSlider::SC_FirstHandle, this);
    const QRect r2 = style()->subControlRect(
        RangeSliderStyle::CC_RangeSlider, &opt, QStyleOptionRangeSlider::SC_SecondHandle, this);

    first_.pressed = false;
    second_.pressed = false;
    blockDragMove_ = false;

    const bool overlapped = !crossingEnabled_ && qFuzzyIsNull(first_.value - second_.value);

    // Case 1: Direct press on either handle.
    if (hit == QStyleOptionRangeSlider::SC_FirstHandle
        || hit == QStyleOptionRangeSlider::SC_SecondHandle) {
        touchPressPos_ = pos;
        touchDragStarted_ = (event->source() == Qt::MouseEventNotSynthesized);

        if (overlapped) {
            first_.pressed = true;
            second_.pressed = true;
        } else {
            const bool isFirst = (hit == QStyleOptionRangeSlider::SC_FirstHandle);
            setHandlePressed(isFirst, true, isFirst ? r1 : r2);
        }
        syncNativeSliders();
        update();
        return;
    }

    // Case 2: Click along the groove track.
    if (hit == QStyleOptionRangeSlider::SC_Groove) {
        const double rawClickedVal = valueFromPoint(pos, opt, r1);
        const double lo = std::min(first_.value, second_.value);
        const double hi = std::max(first_.value, second_.value);

        // Case 2a: Click inside the active range span -> initiate whole-range dragging.
        if (rangeDraggingEnabled_ && !overlapped && rawClickedVal >= lo && rawClickedVal <= hi) {
            rangeDragging_ = true;
            rangeDragAnchor_ = rawClickedVal;
            touchPressPos_ = pos;
            touchDragStarted_ = (event->source() == Qt::MouseEventNotSynthesized);
            return;
        }

        // Case 2b: Click outside the active range span -> jump or page-step the nearest handle.
        const double clickedVal = applySnap(rawClickedVal);

        bool moveFirst = false;
        if (overlapped) {
            moveFirst = (from_ <= to_) ? (clickedVal < first_.value) : (clickedVal > first_.value);
        } else {
            moveFirst
                = (std::abs(clickedVal - first_.value) <= std::abs(clickedVal - second_.value));
        }

        const int absButtons = style()->styleHint(QStyle::SH_Slider_AbsoluteSetButtons, &opt, this);
        const bool jumpDirectly = (absButtons & event->button()) != 0;

        blockDragMove_ = !jumpDirectly;
        touchDragStarted_ = true;

        if (moveFirst) {
            const double targetVal = resolveGrooveTarget(first_.value, clickedVal, jumpDirectly);
            setHandlePressed(true, true, r1);
            if (live_) {
                setValues(targetVal, second_.value);
                emit firstMoved();
            } else {
                setVisualDragValue(true, targetVal);
            }
        } else {
            const double targetVal = resolveGrooveTarget(second_.value, clickedVal, jumpDirectly);
            setHandlePressed(false, true, r2);
            if (live_) {
                setValues(first_.value, targetVal);
                emit secondMoved();
            } else {
                setVisualDragValue(false, targetVal);
            }
        }
        syncNativeSliders();
        update();
    }
}

void RangeSlider::mouseMoveEvent(QMouseEvent *event)
{
    QStyleOptionRangeSlider opt;
    initRangeStyleOption(&opt);
    const QPoint pos = event->position().toPoint();

    if (!first_.pressed && !second_.pressed && !rangeDragging_) {
        updateHoverState(pos, opt);
        return;
    }

    if (blockDragMove_) {
        return;
    }

    const QRect r1 = style()->subControlRect(
        RangeSliderStyle::CC_RangeSlider, &opt, QStyleOptionRangeSlider::SC_FirstHandle, this);

    if (!touchDragStarted_) {
        const int delta = (orientation_ == Qt::Horizontal) ? std::abs(pos.x() - touchPressPos_.x())
                                                           : std::abs(pos.y() - touchPressPos_.y());
        if (delta < touchDragThreshold_) {
            return;
        }
        touchDragStarted_ = true;
    }

    const double rawVal = valueFromPoint(pos, opt, r1);

    // Shift both handles together while preserving the active interval span.
    if (rangeDragging_) {
        double delta = rawVal - rangeDragAnchor_;
        if (snapMode_ == SnapMode::SnapAlways && stepSize_ > 0.0) {
            delta = std::round(delta / stepSize_) * stepSize_;
        }

        const double minBound = std::min(from_, to_);
        const double maxBound = std::max(from_, to_);
        const double lo = std::min(first_.value, second_.value);
        const double hi = std::max(first_.value, second_.value);

        // Clamp delta so neither handle exceeds the slider bounds.
        delta = std::clamp(delta, minBound - lo, maxBound - hi);
        if (!qFuzzyIsNull(delta)) {
            rangeDragAnchor_ += delta;
            if (live_) {
                setValues(first_.value + delta, second_.value + delta, true);
                emit firstMoved();
                emit secondMoved();
            } else {
                setVisualDragValue(true, valueAt(first_.position) + delta);
                setVisualDragValue(false, valueAt(second_.position) + delta);
            }
        }
        return;
    }

    const double newVal = (snapMode_ == SnapMode::SnapAlways) ? applySnap(rawVal) : rawVal;

    // Resolve ownership once drag direction moves away from an overlapped handle pair.
    if (first_.pressed && second_.pressed) {
        if (qFuzzyIsNull(rawVal - first_.value)) {
            return;
        }

        const bool dragTowardFirst = (from_ <= to_) ? (rawVal < first_.value)
                                                    : (rawVal > first_.value);
        first_.pressed = false;
        second_.pressed = false;
        setHandlePressed(dragTowardFirst, true, r1);
    }

    if (first_.pressed) {
        if (live_) {
            setValues(newVal, second_.value, true);
            emit firstMoved();
        } else {
            setVisualDragValue(true, newVal);
        }
    } else if (second_.pressed) {
        if (live_) {
            setValues(first_.value, newVal, true);
            emit secondMoved();
        } else {
            setVisualDragValue(false, newVal);
        }
    }
}

void RangeSlider::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event);
        return;
    }

    if (!first_.pressed && !second_.pressed && !rangeDragging_) {
        return;
    }

    QStyleOptionRangeSlider opt;
    initRangeStyleOption(&opt);

    // Finalize whole-range drag, applying deferred updates or release-snapping if configured.
    if (rangeDragging_) {
        rangeDragging_ = false;
        if (!live_) {
            double f1 = valueAt(first_.position);
            double f2 = valueAt(second_.position);
            if (snapMode_ == SnapMode::SnapOnRelease && stepSize_ > 0.0) {
                const double span = f2 - f1;
                f1 = applySnap(f1);
                f2 = f1 + span;
            }
            setValues(f1, f2, true);
            emit firstMoved();
            emit secondMoved();
        }
        updateHoverState(event->position().toPoint(), opt);
        update();
        return;
    }

    const QRect r1 = style()->subControlRect(
        RangeSliderStyle::CC_RangeSlider, &opt, QStyleOptionRangeSlider::SC_FirstHandle, this);
    const QRect r2 = style()->subControlRect(
        RangeSliderStyle::CC_RangeSlider, &opt, QStyleOptionRangeSlider::SC_SecondHandle, this);

    const bool isUnresolvedOverlap = (first_.pressed && second_.pressed);

    if (!isUnresolvedOverlap) {
        if (first_.pressed) {
            double finalVal = live_ ? first_.value : valueAt(first_.position);
            if (snapMode_ == SnapMode::SnapOnRelease && stepSize_ > 0.0) {
                finalVal = applySnap(finalVal);
            }
            setValues(finalVal, second_.value, true);
            if (!live_) {
                emit firstMoved();
            }
            updateNativePress(firstSlider_, false, r1);
        } else if (second_.pressed) {
            double finalVal = live_ ? second_.value : valueAt(second_.position);
            if (snapMode_ == SnapMode::SnapOnRelease && stepSize_ > 0.0) {
                finalVal = applySnap(finalVal);
            }
            setValues(first_.value, finalVal, true);
            if (!live_) {
                emit secondMoved();
            }
            updateNativePress(secondSlider_, false, r2);
        }
    }

    first_.pressed = false;
    second_.pressed = false;
    blockDragMove_ = false;

    updateHoverState(event->position().toPoint(), opt);
    syncNativeSliders();
    update();
}

void RangeSlider::leaveEvent(QEvent *event)
{
    if (first_.hovered) {
        first_.hovered = false;
        updateNativeHover(firstSlider_, false, QRect());
    }
    if (second_.hovered) {
        second_.hovered = false;
        updateNativeHover(secondSlider_, false, QRect());
    }
    update();
    QWidget::leaveEvent(event);
}

void RangeSlider::keyPressEvent(QKeyEvent *event)
{
    auto increase = [&]() {
        if (firstHandleActive_) {
            firstIncrease();
            emit firstMoved();
        } else {
            secondIncrease();
            emit secondMoved();
        }
    };

    auto decrease = [&]() {
        if (firstHandleActive_) {
            firstDecrease();
            emit firstMoved();
        } else {
            secondDecrease();
            emit secondMoved();
        }
    };

    switch (event->key()) {
    case Qt::Key_Right:
    case Qt::Key_Up:
        mirrored_ ? decrease() : increase();
        event->accept();
        break;

    case Qt::Key_Left:
    case Qt::Key_Down:
        mirrored_ ? increase() : decrease();
        event->accept();
        break;

    case Qt::Key_Home:
        if (firstHandleActive_) {
            setValues(from_, second_.value);
            emit firstMoved();
        } else {
            setValues(first_.value, from_);
            emit secondMoved();
        }
        event->accept();
        break;

    case Qt::Key_End:
        if (firstHandleActive_) {
            setValues(to_, second_.value);
            emit firstMoved();
        } else {
            setValues(first_.value, to_);
            emit secondMoved();
        }
        event->accept();
        break;

    default:
        QWidget::keyPressEvent(event);
        break;
    }
}

void RangeSlider::wheelEvent(QWheelEvent *event)
{
    const int delta = event->angleDelta().y();
    if (delta == 0) {
        QWidget::wheelEvent(event);
        return;
    }

    const bool stepUp = mirrored_ ? (delta < 0) : (delta > 0);

    bool targetFirst = firstHandleActive_;
    if (first_.hovered) {
        targetFirst = true;
        firstHandleActive_ = true;
    } else if (second_.hovered) {
        targetFirst = false;
        firstHandleActive_ = false;
    }

    if (targetFirst) {
        stepUp ? firstIncrease() : firstDecrease();
        emit firstMoved();
    } else {
        stepUp ? secondIncrease() : secondDecrease();
        emit secondMoved();
    }

    event->accept();
}

void RangeSlider::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (styleSheet().isEmpty() && qApp && !qApp->styleSheet().isEmpty()) {
        setStyleSheet(QStringLiteral("/* inherit app qss */"));
    }
}

// ============================================================================
// QSS Style Property Accessors & Reset
// ============================================================================

template<typename T>
void RangeSlider::setStyleProperty(T &member, const T &value, bool affectsGeometry)
{
    if (member == value) {
        return;
    }

    member = value;
    syncNativeSliders();
    if (affectsGeometry) {
        updateGeometry();
    }
    update();
}

QColor RangeSlider::grooveColor() const
{
    return grooveColor_;
}
void RangeSlider::setGrooveColor(const QColor &c)
{
    setStyleProperty(grooveColor_, c);
}

QColor RangeSlider::addPageColor() const
{
    return addPageColor_;
}
void RangeSlider::setAddPageColor(const QColor &c)
{
    setStyleProperty(addPageColor_, c);
}

QColor RangeSlider::subPageColor() const
{
    return subPageColor_;
}
void RangeSlider::setSubPageColor(const QColor &c)
{
    setStyleProperty(subPageColor_, c);
}

QColor RangeSlider::subPageDisabledColor() const
{
    return subPageDisabledColor_;
}
void RangeSlider::setSubPageDisabledColor(const QColor &c)
{
    setStyleProperty(subPageDisabledColor_, c);
}

int RangeSlider::grooveThickness() const
{
    return grooveThickness_;
}
void RangeSlider::setGrooveThickness(int thickness)
{
    setStyleProperty(grooveThickness_, thickness, true);
}

int RangeSlider::grooveRadius() const
{
    return grooveRadius_;
}
void RangeSlider::setGrooveRadius(int radius)
{
    setStyleProperty(grooveRadius_, radius);
}

QColor RangeSlider::handleColor() const
{
    return handleColor_;
}
void RangeSlider::setHandleColor(const QColor &c)
{
    setStyleProperty(handleColor_, c);
}

QColor RangeSlider::handleBorderColor() const
{
    return handleBorderColor_;
}
void RangeSlider::setHandleBorderColor(const QColor &c)
{
    setStyleProperty(handleBorderColor_, c);
}

QColor RangeSlider::handleHoverColor() const
{
    return handleHoverColor_;
}
void RangeSlider::setHandleHoverColor(const QColor &c)
{
    setStyleProperty(handleHoverColor_, c);
}

QColor RangeSlider::handleHoverBorderColor() const
{
    return handleHoverBorderColor_;
}
void RangeSlider::setHandleHoverBorderColor(const QColor &c)
{
    setStyleProperty(handleHoverBorderColor_, c);
}

QColor RangeSlider::handlePressedColor() const
{
    return handlePressedColor_;
}
void RangeSlider::setHandlePressedColor(const QColor &c)
{
    setStyleProperty(handlePressedColor_, c);
}

QColor RangeSlider::handlePressedBorderColor() const
{
    return handlePressedBorderColor_;
}
void RangeSlider::setHandlePressedBorderColor(const QColor &c)
{
    setStyleProperty(handlePressedBorderColor_, c);
}

QColor RangeSlider::handleDisabledColor() const
{
    return handleDisabledColor_;
}
void RangeSlider::setHandleDisabledColor(const QColor &c)
{
    setStyleProperty(handleDisabledColor_, c);
}

int RangeSlider::handleSize() const
{
    return handleSize_;
}
void RangeSlider::setHandleSize(int size)
{
    setStyleProperty(handleSize_, size, true);
}

int RangeSlider::handleRadius() const
{
    return handleRadius_;
}
void RangeSlider::setHandleRadius(int radius)
{
    setStyleProperty(handleRadius_, radius);
}

int RangeSlider::handleBorderWidth() const
{
    return handleBorderWidth_;
}
void RangeSlider::setHandleBorderWidth(int width)
{
    setStyleProperty(handleBorderWidth_, width, true);
}

QSlider::TickPosition RangeSlider::tickPosition() const
{
    return tickPosition_;
}

void RangeSlider::setTickPosition(QSlider::TickPosition position)
{
    if (tickPosition_ == position) {
        return;
    }

    tickPosition_ = position;
    syncNativeSliders();
    updateGeometry();
    update();
    emit tickPositionChanged(position);
}

double RangeSlider::tickInterval() const
{
    return tickInterval_;
}

void RangeSlider::setTickInterval(double interval)
{
    if (!std::isfinite(interval)) {
        return;
    }
    if (interval < 0.0 || qFuzzyIsNull(tickInterval_ - interval)) {
        return;
    }

    tickInterval_ = interval;
    update();
    emit tickIntervalChanged(interval);
}

QColor RangeSlider::tickColor() const
{
    return tickColor_;
}
void RangeSlider::setTickColor(const QColor &c)
{
    setStyleProperty(tickColor_, c);
}

int RangeSlider::tickLength() const
{
    return tickLength_;
}
void RangeSlider::setTickLength(int length)
{
    setStyleProperty(tickLength_, length, true);
}

int RangeSlider::tickOffset() const
{
    return tickOffset_;
}
void RangeSlider::setTickOffset(int offset)
{
    setStyleProperty(tickOffset_, offset, true);
}

/**
 * @brief Resets all custom QSS style properties back to their unset defaults.
 *
 * Called automatically during `RangeSliderStyle::polish` and `unpolish` so removed
 * stylesheet rules cleanly revert back to native OS styling.
 */
void RangeSlider::resetStyleProperties()
{
    grooveColor_ = QColor();
    addPageColor_ = QColor();
    subPageColor_ = QColor();
    subPageDisabledColor_ = QColor();

    handleColor_ = QColor();
    handleBorderColor_ = QColor();
    handleHoverColor_ = QColor();
    handleHoverBorderColor_ = QColor();
    handlePressedColor_ = QColor();
    handlePressedBorderColor_ = QColor();
    handleDisabledColor_ = QColor();

    grooveThickness_ = -1;
    grooveRadius_ = -1;
    handleSize_ = -1;
    handleRadius_ = -1;
    handleBorderWidth_ = -1;

    tickColor_ = QColor();
    tickLength_ = -1;
    tickOffset_ = -1;

    syncNativeSliders();
    updateGeometry();
    update();
}
