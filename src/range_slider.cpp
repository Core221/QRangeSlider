#include "range_slider.hpp"

RangeSlider::RangeSlider(QWidget *parent)
    : RangeSlider(Qt::Horizontal, parent)
{}

RangeSlider::RangeSlider(Qt::Orientation orientation, QWidget *parent)
    : QWidget(parent)
    , orientation_(orientation)
    , touchDragThreshold_(QApplication::styleHints()->startDragDistance())
{
    if (!qobject_cast<RangeSliderStyle *>(QApplication::style())) {
        QApplication::setStyle(new RangeSliderStyle());
    }

    handleStyle_ = new HandleOnlySliderStyle();
    firstSlider_ = new QSlider(orientation, this);
    secondSlider_ = new QSlider(orientation, this);
    handleStyle_->setParent(firstSlider_);

    for (QSlider *s : {firstSlider_, secondSlider_}) {
        s->setStyle(handleStyle_);
        s->setRange(0, 10000);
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

bool RangeSlider::hasCustomQss() const
{
    return trackColor_.isValid() || remainderColor_.isValid() || backgroundColorEnabled_.isValid()
           || handleColor_.isValid() || handleSize_ > 0 || trackHeight_ > 0;
}

void RangeSlider::syncSingleNativeSlider(QSlider *slider, const RangeHandle &handle)
{
    slider->setOrientation(orientation_);
    slider->setGeometry(rect());
    slider->setEnabled(isEnabled());

    {
        QSignalBlocker blocker(slider);
        slider->setSliderPosition(
            qRound(std::clamp(handle.visualPosition, 0.0, 1.0) * slider->maximum()));
        slider->setSliderDown(handle.pressed);
    }

    // Build style option to query the exact native handle rect from the active style
    QStyleOptionSlider opt;
    opt.initFrom(slider);
    opt.orientation = slider->orientation();
    opt.upsideDown = (slider->orientation() == Qt::Vertical);
    opt.rect = slider->rect();
    opt.minimum = slider->minimum();
    opt.maximum = slider->maximum();
    opt.sliderPosition = slider->sliderPosition();

    // Clip the helper slider to its own handle bounds (including a 2px margin for shadows/hover)
    const QRect handleRect
        = slider->style()->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle, slider);
    slider->setMask(QRegion(handleRect.adjusted(-2, -2, 2, 2)));
}

void RangeSlider::syncNativeSliders()
{
    if (!firstSlider_ || !secondSlider_) {
        return;
    }

    // Hide native helper sliders when custom QSS styling takes over rendering
    if (hasCustomQss()) {
        firstSlider_->hide();
        secondSlider_->hide();
        return;
    }

    firstSlider_->show();
    secondSlider_->show();

    syncSingleNativeSlider(firstSlider_, first_);
    syncSingleNativeSlider(secondSlider_, second_);

    // Bring the actively pressed handle to the front in case handles overlap
    if (first_.pressed) {
        firstSlider_->raise();
    } else if (second_.pressed) {
        secondSlider_->raise();
    }
}

void RangeSlider::updateNativeHover(QSlider *slider, bool hovered, const QRect &handleRect)
{
    if (!slider || hasCustomQss()) {
        return;
    }
    const QPointF center = handleRect.center();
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

void RangeSlider::updateNativePress(QSlider *slider, bool pressed, const QRect &handleRect)
{
    if (!slider || hasCustomQss()) {
        return;
    }

    // Simulate a native mouse press/release on the handle center to trigger OS animations
    const QEvent::Type type = pressed ? QEvent::MouseButtonPress : QEvent::MouseButtonRelease;
    const Qt::MouseButtons buttons = pressed ? Qt::LeftButton : Qt::NoButton;
    const QPointF center = handleRect.center();

    QMouseEvent event(type, center, center, Qt::LeftButton, buttons, Qt::NoModifier);
    QCoreApplication::sendEvent(slider, &event);
}

void RangeSlider::initRangeStyleOption(QStyleOptionRangeSlider *opt) const
{
    opt->initFrom(this);
    opt->subControls = QStyleOptionRangeSlider::SC_All;
    opt->orientation = orientation_;
    opt->firstVisualPosition = first_.visualPosition;
    opt->secondVisualPosition = second_.visualPosition;
    opt->firstHovered = first_.hovered;
    opt->firstPressed = first_.pressed;
    opt->secondHovered = second_.hovered;
    opt->secondPressed = second_.pressed;

    opt->trackColor = trackColor_;
    opt->remainderColor = remainderColor_;
    opt->backgroundColorEnabled = backgroundColorEnabled_;
    opt->backgroundColorDisabled = backgroundColorDisabled_;
    opt->handleColor = handleColor_;
    opt->handleBorderColor = handleBorderColor_;
    opt->handleHoverColor = handleHoverColor_;
    opt->handleHoverBorderColor = handleHoverBorderColor_;
    opt->handlePressedColor = handlePressedColor_;
    opt->handlePressedBorderColor = handlePressedBorderColor_;
    opt->trackHeight = trackHeight_;
    opt->trackRadius = trackRadius_;
    opt->handleSize = handleSize_;
    opt->handleRadius = handleRadius_;
}

bool RangeSlider::crossingEnabled() const
{
    return crossingEnabled_;
}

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
    if (threshold < 0.0 || qFuzzyIsNull(touchDragThreshold_ - threshold)) {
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

void RangeSlider::setValues(double firstVal, double secondVal, bool emitSignals)
{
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

double RangeSlider::valueAt(double position) const
{
    position = std::clamp(position, 0.0, 1.0);
    return from_ + position * (to_ - from_);
}

double RangeSlider::positionAt(double value) const
{
    if (qFuzzyIsNull(from_ - to_)) {
        return 0.0;
    }
    return (value - from_) / (to_ - from_);
}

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
    if (event->type() == QEvent::EnabledChange || event->type() == QEvent::StyleChange) {
        syncNativeSliders();
    }
}

QSize RangeSlider::calculateSizeHint(int defaultLength) const
{
    ensurePolished();

    QStyleOptionSlider opt;
    opt.initFrom(this);
    opt.orientation = orientation_;

    // Query base style metrics
    const int borderWidth = style()->pixelMetric(QStyle::PM_DefaultFrameWidth, &opt, this);
    const int nativeLength = style()->pixelMetric(QStyle::PM_SliderLength, &opt, this);
    const int nativeThickness = style()->pixelMetric(QStyle::PM_SliderThickness, &opt, this);

    // Account for custom QSS handle or track overrides
    const int effectiveLength = (handleSize_ > 0) ? (handleSize_ + borderWidth + 2) : nativeLength;
    const int effectiveThickness = std::max({nativeThickness, trackHeight_, effectiveLength});

    // Use either the preferred default length or enough space for two adjacent handles
    const int mainLength = (defaultLength > 0) ? defaultLength : (effectiveLength * 2);

    QSize baseSize(mainLength, effectiveThickness);
    if (orientation_ == Qt::Vertical) {
        baseSize.transpose();
    }

    const QSize nativeSize = style()->sizeFromContents(QStyle::CT_Slider, &opt, baseSize, this);
    return nativeSize.expandedTo(baseSize);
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

double RangeSlider::valueFromPoint(
    const QPoint &pos, const QStyleOptionRangeSlider &opt, const QRect &handleRect) const
{
    const QRect groove = style()->subControlRect(
        RangeSliderStyle::CC_RangeSlider, &opt, QStyleOptionRangeSlider::SC_Groove, this);

    // Map pixel coordinate to a normalized [0.0, 1.0] visual position along the groove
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

double RangeSlider::applySnap(double value) const
{
    if (snapMode_ == SnapMode::NoSnap || stepSize_ <= 0.0) {
        return value;
    }
    return from_ + std::round((value - from_) / stepSize_) * stepSize_;
}

double RangeSlider::resolveGrooveTarget(double currentVal, double clickedVal, bool jumpDirectly) const
{
    if (jumpDirectly) {
        return clickedVal;
    }

    // Move by a page step (10x stepSize_ or 10% of total range) towards the clicked position
    const double pageStep = (stepSize_ > 0.0) ? (stepSize_ * 10.0) : (std::abs(to_ - from_) * 0.1);
    return (clickedVal > currentVal) ? std::min(clickedVal, currentVal + pageStep)
                                     : std::max(clickedVal, currentVal - pageStep);
}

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

    const bool overlapped = !crossingEnabled_ && qFuzzyIsNull(first_.value - second_.value);

    // Case 1: User clicked directly on one of the handles
    if (hit == QStyleOptionRangeSlider::SC_FirstHandle
        || hit == QStyleOptionRangeSlider::SC_SecondHandle) {
        if (overlapped) {
            // Mark both as pressed; mouseMoveEvent will resolve the active one based on drag direction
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

    // Case 2: User clicked on the track/groove
    if (hit == QStyleOptionRangeSlider::SC_Groove) {
        const double clickedVal = applySnap(valueFromPoint(pos, opt, r1));

        bool moveFirst = false;
        if (overlapped) {
            moveFirst = (from_ <= to_) ? (clickedVal < first_.value) : (clickedVal > first_.value);
        } else {
            moveFirst
                = (std::abs(clickedVal - first_.value) <= std::abs(clickedVal - second_.value));
        }

        const int absButtons = style()->styleHint(QStyle::SH_Slider_AbsoluteSetButtons, &opt, this);
        const bool jumpDirectly = (absButtons & event->button()) != 0;

        // Suppress valueChanged during direct-jump drags when live_ is disabled
        const bool emitNow = !jumpDirectly || live_;

        if (moveFirst) {
            const double targetVal = resolveGrooveTarget(first_.value, clickedVal, jumpDirectly);
            if (jumpDirectly) {
                setHandlePressed(true, true, r1);
            } else {
                firstHandleActive_ = true;
            }
            setValues(targetVal, second_.value, emitNow);
            if (emitNow) {
                emit firstMoved();
            }
        } else {
            const double targetVal = resolveGrooveTarget(second_.value, clickedVal, jumpDirectly);
            if (jumpDirectly) {
                setHandlePressed(false, true, r2);
            } else {
                firstHandleActive_ = false;
            }
            setValues(first_.value, targetVal, emitNow);
            if (emitNow) {
                emit secondMoved();
            }
        }
    }
}

void RangeSlider::mouseMoveEvent(QMouseEvent *event)
{
    QStyleOptionRangeSlider opt;
    initRangeStyleOption(&opt);
    const QPoint pos = event->position().toPoint();

    // Case 1: Hover mode (neither handle is pressed)
    if (!first_.pressed && !second_.pressed) {
        const auto hit
            = style()->hitTestComplexControl(RangeSliderStyle::CC_RangeSlider, &opt, pos, this);
        const bool h1 = (hit == QStyleOptionRangeSlider::SC_FirstHandle);
        const bool h2 = (hit == QStyleOptionRangeSlider::SC_SecondHandle);

        if (first_.hovered != h1) {
            first_.hovered = h1;
            const QRect r1 = style()->subControlRect(
                RangeSliderStyle::CC_RangeSlider,
                &opt,
                QStyleOptionRangeSlider::SC_FirstHandle,
                this);
            updateNativeHover(firstSlider_, h1, r1);
            update();
        }
        if (second_.hovered != h2) {
            second_.hovered = h2;
            const QRect r2 = style()->subControlRect(
                RangeSliderStyle::CC_RangeSlider,
                &opt,
                QStyleOptionRangeSlider::SC_SecondHandle,
                this);
            updateNativeHover(secondSlider_, h2, r2);
            update();
        }
        return;
    }

    // Case 2: Drag mode
    const QRect r1 = style()->subControlRect(
        RangeSliderStyle::CC_RangeSlider, &opt, QStyleOptionRangeSlider::SC_FirstHandle, this);

    const double rawVal = valueFromPoint(pos, opt, r1);
    const double newVal = (snapMode_ == SnapMode::SnapAlways) ? applySnap(rawVal) : rawVal;

    // Resolve which handle takes ownership when dragging from an overlapped position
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

    // Update active handle value and suppress signals if live_ is disabled
    if (first_.pressed) {
        setValues(newVal, second_.value, live_);
        if (live_) {
            emit firstMoved();
        }
    } else if (second_.pressed) {
        setValues(first_.value, newVal, live_);
        if (live_) {
            emit secondMoved();
        }
    }
}

void RangeSlider::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event);
        return;
    }

    if (!first_.pressed && !second_.pressed) {
        return;
    }

    QStyleOptionRangeSlider opt;
    initRangeStyleOption(&opt);
    const QRect r1 = style()->subControlRect(
        RangeSliderStyle::CC_RangeSlider, &opt, QStyleOptionRangeSlider::SC_FirstHandle, this);
    const QRect r2 = style()->subControlRect(
        RangeSliderStyle::CC_RangeSlider, &opt, QStyleOptionRangeSlider::SC_SecondHandle, this);

    // If both flags are still true, the user clicked overlapped handles without dragging
    const bool isUnresolvedOverlap = (first_.pressed && second_.pressed);

    if (!isUnresolvedOverlap) {
        bool emittedOnSnap = false;

        // Apply final snapping if SnapOnRelease is configured
        if (snapMode_ == SnapMode::SnapOnRelease && stepSize_ > 0.0) {
            if (first_.pressed) {
                const double snapped = applySnap(first_.value);
                emittedOnSnap = !qFuzzyIsNull(snapped - first_.value);
                setValues(snapped, second_.value);
            } else if (second_.pressed) {
                const double snapped = applySnap(second_.value);
                emittedOnSnap = !qFuzzyIsNull(snapped - second_.value);
                setValues(first_.value, snapped);
            }
        }

        // Emit final movement and value signals when live_ updates were suppressed during dragging
        if (!live_) {
            if (first_.pressed) {
                emit firstMoved();
                if (!emittedOnSnap) {
                    emit firstValueChanged(first_.value);
                }
            }
            if (second_.pressed) {
                emit secondMoved();
                if (!emittedOnSnap) {
                    emit secondValueChanged(second_.value);
                }
            }
        }

        // Reset native pressed states
        if (first_.pressed) {
            updateNativePress(firstSlider_, false, r1);
        }
        if (second_.pressed) {
            updateNativePress(secondSlider_, false, r2);
        }
    }

    first_.pressed = false;
    second_.pressed = false;

    // Re-evaluate hover state at the release position
    const QPoint pos = event->position().toPoint();
    const auto hit
        = style()->hitTestComplexControl(RangeSliderStyle::CC_RangeSlider, &opt, pos, this);
    first_.hovered = (hit == QStyleOptionRangeSlider::SC_FirstHandle);
    second_.hovered = (hit == QStyleOptionRangeSlider::SC_SecondHandle);
    updateNativeHover(firstSlider_, first_.hovered, r1);
    updateNativeHover(secondSlider_, second_.hovered, r2);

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

QColor RangeSlider::trackColor() const
{
    return trackColor_;
}
void RangeSlider::setTrackColor(const QColor &c)
{
    trackColor_ = c;
    syncNativeSliders();
    update();
}
QColor RangeSlider::remainderColor() const
{
    return remainderColor_;
}
void RangeSlider::setRemainderColor(const QColor &c)
{
    remainderColor_ = c;
    syncNativeSliders();
    update();
}
QColor RangeSlider::backgroundColorEnabled() const
{
    return backgroundColorEnabled_;
}
void RangeSlider::setBackgroundColorEnabled(const QColor &c)
{
    backgroundColorEnabled_ = c;
    syncNativeSliders();
    update();
}
QColor RangeSlider::backgroundColorDisabled() const
{
    return backgroundColorDisabled_;
}
void RangeSlider::setBackgroundColorDisabled(const QColor &c)
{
    backgroundColorDisabled_ = c;
    syncNativeSliders();
    update();
}
QColor RangeSlider::handleColor() const
{
    return handleColor_;
}
void RangeSlider::setHandleColor(const QColor &c)
{
    handleColor_ = c;
    syncNativeSliders();
    update();
}
QColor RangeSlider::handleBorderColor() const
{
    return handleBorderColor_;
}
void RangeSlider::setHandleBorderColor(const QColor &c)
{
    handleBorderColor_ = c;
    syncNativeSliders();
    update();
}
QColor RangeSlider::handleHoverColor() const
{
    return handleHoverColor_;
}
void RangeSlider::setHandleHoverColor(const QColor &c)
{
    handleHoverColor_ = c;
    syncNativeSliders();
    update();
}
QColor RangeSlider::handleHoverBorderColor() const
{
    return handleHoverBorderColor_;
}
void RangeSlider::setHandleHoverBorderColor(const QColor &c)
{
    handleHoverBorderColor_ = c;
    syncNativeSliders();
    update();
}
QColor RangeSlider::handlePressedColor() const
{
    return handlePressedColor_;
}
void RangeSlider::setHandlePressedColor(const QColor &c)
{
    handlePressedColor_ = c;
    syncNativeSliders();
    update();
}
QColor RangeSlider::handlePressedBorderColor() const
{
    return handlePressedBorderColor_;
}
void RangeSlider::setHandlePressedBorderColor(const QColor &c)
{
    handlePressedBorderColor_ = c;
    syncNativeSliders();
    update();
}

int RangeSlider::trackHeight() const
{
    return trackHeight_;
}
void RangeSlider::setTrackHeight(int h)
{
    trackHeight_ = h;
    syncNativeSliders();
    updateGeometry();
    update();
}
int RangeSlider::trackRadius() const
{
    return trackRadius_;
}
void RangeSlider::setTrackRadius(int r)
{
    trackRadius_ = r;
    syncNativeSliders();
    update();
}
int RangeSlider::handleSize() const
{
    return handleSize_;
}
void RangeSlider::setHandleSize(int s)
{
    handleSize_ = s;
    syncNativeSliders();
    updateGeometry();
    update();
}
int RangeSlider::handleRadius() const
{
    return handleRadius_;
}
void RangeSlider::setHandleRadius(int r)
{
    handleRadius_ = r;
    syncNativeSliders();
    update();
}
