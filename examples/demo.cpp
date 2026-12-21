#include <QApplication>
#include <QEasingCurve>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPolygonF>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>
#include <QWidget>
#include <vector>

#include "range_slider.hpp"
#include "range_slider_style.hpp"

class CursorOverlay : public QWidget {
  public:
    explicit CursorOverlay(QWidget *parent) : QWidget(parent) {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
    }

    void setCursorState(const QPointF &pos, bool pressed) {
        pos_ = pos;
        pressed_ = pressed;
        update();
    }

  protected:
    void paintEvent(QPaintEvent *) override {
        if (pos_.isNull()) {
            return;
        }
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        if (pressed_) {
            p.setPen(QPen(QColor(0, 120, 215, 180), 2.0));
            p.setBrush(QColor(0, 120, 215, 45));
            p.drawEllipse(pos_, 14.0, 14.0);
        }

        QPolygonF arrow;
        arrow << pos_ << pos_ + QPointF(0, 18) << pos_ + QPointF(4.5, 14) << pos_ + QPointF(8, 21) << pos_ + QPointF(10.5, 20) << pos_ + QPointF(7, 13) << pos_ + QPointF(13, 13);

        p.setPen(QPen(Qt::black, 1.3));
        p.setBrush(Qt::white);
        p.drawPolygon(arrow);
    }

  private:
    QPointF pos_;
    bool pressed_ = false;
};

struct DemoStep {
    QWidget *target = nullptr;
    double fromRatio = 0.0;
    double toRatio = 0.0;
    bool press = false;
    int durationMs = 700;
};

class DemoWindow : public QWidget {
  public:
    DemoWindow() {
        setWindowTitle("QRangeSlider — Feature Showcase");
        resize(660, 360);

        auto *root = new QHBoxLayout(this);
        auto *leftCol = new QVBoxLayout();
        leftCol->setSpacing(10);

        // 1. Reference QSlider
        leftCol->addWidget(new QLabel("1. Native QSlider (Reference)"));
        refSlider_ = new QSlider(Qt::Horizontal);
        refSlider_->setRange(0, 100);
        refSlider_->setValue(30);
        leftCol->addWidget(refSlider_);

        // 2. Standard RangeSlider (crossing disabled) + live values
        lblNormal_ = new QLabel("2. RangeSlider (No Crossing) — [0.25 – 0.75]");
        leftCol->addWidget(lblNormal_);
        rsNormal_ = new RangeSlider(Qt::Horizontal);
        rsNormal_->setCrossingEnabled(false);
        rsNormal_->setValues(0.25, 0.75);
        auto updateNormalLbl = [this]() {
            lblNormal_->setText(
                QString("2. RangeSlider (No Crossing) — [%1 – %2]").arg(rsNormal_->effectiveFirstValue(), 0, 'f', 2).arg(rsNormal_->effectiveSecondValue(), 0, 'f', 2));
        };
        connect(rsNormal_, &RangeSlider::firstMoved, this, updateNormalLbl);
        connect(rsNormal_, &RangeSlider::secondMoved, this, updateNormalLbl);
        leftCol->addWidget(rsNormal_);

        // 3. Crossing Mode + live values
        lblCross_ = new QLabel("3. Crossing Enabled — [0.30 – 0.70]");
        leftCol->addWidget(lblCross_);
        rsCross_ = new RangeSlider(Qt::Horizontal);
        rsCross_->setCrossingEnabled(true);
        rsCross_->setValues(0.30, 0.70);
        auto updateCrossLbl = [this]() {
            lblCross_->setText(QString("3. Crossing Enabled — [%1 – %2] (crossed: %3)")
                                   .arg(rsCross_->effectiveFirstValue(), 0, 'f', 2)
                                   .arg(rsCross_->effectiveSecondValue(), 0, 'f', 2)
                                   .arg(rsCross_->handlesCrossed() ? "true" : "false"));
        };
        connect(rsCross_, &RangeSlider::firstMoved, this, updateCrossLbl);
        connect(rsCross_, &RangeSlider::secondMoved, this, updateCrossLbl);
        leftCol->addWidget(rsCross_);
        // 4. QSS-Styled + SnapAlways
        leftCol->addWidget(new QLabel("4. Custom QSS Theme + Snap (0.1 steps)"));
        rsStyled_ = new RangeSlider(Qt::Horizontal);
        rsStyled_->setSnapMode(RangeSlider::SnapMode::SnapAlways);
        rsStyled_->setStepSize(0.1);
        rsStyled_->setValues(0.2, 0.8);
        rsStyled_->setStyleSheet(R"(
            RangeSlider {
                qproperty-trackHeight: 6;
                qproperty-trackRadius: 3;
                qproperty-handleSize: 16;
                qproperty-handleRadius: 8;
                qproperty-remainderColor: #3a3f4b;
                qproperty-backgroundColorEnabled: #ff6b35;
                qproperty-handleColor: #ffffff;
                qproperty-handleBorderColor: #ff6b35;
                qproperty-handleHoverColor: #ffe5dc;
                qproperty-handlePressedColor: #d94e1f;
            }
        )");
        leftCol->addWidget(rsStyled_);

        leftCol->addStretch();
        root->addLayout(leftCol, 1);

        // 5. Vertical right
        auto *rightCol = new QVBoxLayout();
        auto *vLbl = new QLabel("5. Vertical");
        vLbl->setAlignment(Qt::AlignCenter);
        rightCol->addWidget(vLbl);
        rsVert_ = new RangeSlider(Qt::Vertical);
        rsVert_->setValues(0.25, 0.75);
        rightCol->addWidget(rsVert_, 1, Qt::AlignHCenter);
        root->addLayout(rightCol);

        overlay_ = new CursorOverlay(this);
        overlay_->setGeometry(rect());
        overlay_->raise();

        QTimer::singleShot(500, this, &DemoWindow::startSequence);
    }

  protected:
    void resizeEvent(QResizeEvent *e) override {
        QWidget::resizeEvent(e);
        if (overlay_) {
            overlay_->setGeometry(rect());
            overlay_->raise();
        }
    }

  private:
    QSlider *refSlider_ = nullptr;
    RangeSlider *rsNormal_ = nullptr;
    RangeSlider *rsCross_ = nullptr;
    RangeSlider *rsStyled_ = nullptr;
    RangeSlider *rsVert_ = nullptr;
    QLabel *lblNormal_ = nullptr;
    QLabel *lblCross_ = nullptr;
    CursorOverlay *overlay_ = nullptr;

    std::vector<DemoStep> steps_;
    size_t currentStep_ = 0;

    QPoint widgetPointAt(QWidget *w, double ratio) const {
        if (auto *rs = qobject_cast<RangeSlider *>(w); rs && rs->vertical()) {
            const int y = qRound((1.0 - ratio) * (w->height() - 20)) + 10;
            return w->mapTo(this, QPoint(w->width() / 2, y));
        }
        const int x = qRound(ratio * (w->width() - 20)) + 10;
        return w->mapTo(this, QPoint(x, w->height() / 2));
    }

    void startSequence() {
        steps_ = {
            {refSlider_, 0.30, 0.30, false, 350}, {refSlider_, 0.30, 0.70, true, 650}, {refSlider_, 0.70, 0.30, true, 650},

            {rsNormal_, 0.25, 0.25, false, 350},  {rsNormal_, 0.25, 0.95, true, 1000}, {rsNormal_, 0.95, 0.95, true, 300},  {rsNormal_, 0.95, 0.25, true, 900},

            {rsCross_, 0.30, 0.30, false, 350},   {rsCross_, 0.30, 0.90, true, 900},   {rsCross_, 0.90, 0.30, true, 800},

            {rsStyled_, 0.20, 0.20, false, 350},  {rsStyled_, 0.20, 0.60, true, 750},  {rsStyled_, 0.60, 0.20, true, 650},

            {rsVert_, 0.75, 0.75, false, 350},    {rsVert_, 0.75, 0.40, true, 750},    {rsVert_, 0.40, 0.75, true, 650},
        };
        runNextStep();
    }
    void runNextStep() {
        if (steps_.empty()) {
            return;
        }
        const DemoStep step = steps_[currentStep_];
        const bool wasPressed = (currentStep_ > 0) && steps_[currentStep_ - 1].press && (steps_[currentStep_ - 1].target == step.target);
        const bool nextPressed = (currentStep_ + 1 < steps_.size()) && steps_[currentStep_ + 1].press && (steps_[currentStep_ + 1].target == step.target);

        auto *anim = new QVariantAnimation(this);
        anim->setStartValue(0.0);
        anim->setEndValue(1.0);
        anim->setDuration(step.durationMs);
        anim->setEasingCurve(QEasingCurve::InOutCubic);

        const QPoint startLocal = step.target->mapFrom(this, widgetPointAt(step.target, step.fromRatio));
        if (step.press && !wasPressed) {
            QMouseEvent pressEv(QEvent::MouseButtonPress, startLocal, startLocal, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
            QCoreApplication::sendEvent(step.target, &pressEv);
        }

        connect(anim, &QVariantAnimation::valueChanged, this, [this, step](const QVariant &v) {
            const double t = v.toDouble();
            const double r = step.fromRatio + t * (step.toRatio - step.fromRatio);
            const QPoint winPos = widgetPointAt(step.target, r);
            const QPoint localPos = step.target->mapFrom(this, winPos);

            overlay_->setCursorState(winPos, step.press);
            QMouseEvent moveEv(QEvent::MouseMove, localPos, localPos, step.press ? Qt::LeftButton : Qt::NoButton, step.press ? Qt::LeftButton : Qt::NoButton, Qt::NoModifier);
            QCoreApplication::sendEvent(step.target, &moveEv);
        });

        connect(anim, &QVariantAnimation::finished, this, [this, step, nextPressed, anim]() {
            if (step.press && !nextPressed) {
                const QPoint endLocal = step.target->mapFrom(this, widgetPointAt(step.target, step.toRatio));
                QMouseEvent relEv(QEvent::MouseButtonRelease, endLocal, endLocal, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
                QCoreApplication::sendEvent(step.target, &relEv);
            }
            anim->deleteLater();
            currentStep_ = (currentStep_ + 1) % steps_.size();
            QTimer::singleShot(nextPressed ? 0 : 150, this, &DemoWindow::runNextStep);
        });

        anim->start();
    }
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyle(new RangeSliderStyle());

    DemoWindow window;
    window.show();
    return app.exec();
}
