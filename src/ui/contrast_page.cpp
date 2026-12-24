#include "ui/contrast_page.h"

#include "core/color_codes.h"
#include "core/settings.h"
#include "ui/color_parts.h"

#include <tk/ui/ui.h>

#include <QApplication>
#include <QClipboard>
#include <QGridLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;
using namespace tk::ui;

namespace colorsmith::ui {

namespace {

constexpr qreal kNormalPt = 12.0;
constexpr qreal kLargePt = 18.0;
/// Normal text AA and AAA, then large text AA and AAA.
constexpr std::array<double, 4> kLevels{4.5, 7.0, 3.0, 4.5};

} // namespace

/// Two sizes of text in the colors that are being compared.
class ContrastPage::Sample : public QWidget
{
public:
    explicit Sample(QWidget* parent)
        : QWidget(parent)
    {
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        connect(notifier(), &StyleNotifier::scaleChanged, this, &QWidget::updateGeometry);
    }

    void setColors(const QColor& text, const QColor& background)
    {
        m_text = text;
        m_background = background;
        update();
    }

    [[nodiscard]] QSize sizeHint() const override { return {scaled(240), scaled(150)}; }

protected:
    void paintEvent(QPaintEvent* /*event*/) override
    {
        QPainter p(this);
        paintSwatch(&p, rect(), m_background, radius::control);
        p.setPen(m_text);
        QFont normal = tk::ui::font(Role::Body);
        normal.setPointSizeF(kNormalPt * textScale());
        QFont large = normal;
        large.setPointSizeF(kLargePt * textScale());
        const int first = QFontMetrics(normal).height();
        const int second = QFontMetrics(large).height();
        const int top = (height() - first - gap::items() - second) / 2;
        p.setFont(normal);
        p.drawText(QRect(0, top, width(), first), Qt::AlignCenter, ContrastPage::tr("Normal text, 12 pt"));
        p.setFont(large);
        p.drawText(QRect(0, top + first + gap::items(), width(), second), Qt::AlignCenter, ContrastPage::tr("Large text, 18 pt"));
    }

private:
    QColor m_text;
    QColor m_background;
};

ContrastPage::ContrastPage(const ToolHost& host, QWidget* parent)
    : QWidget(parent)
    , m_host(host)
    , m_scroll(new QScrollArea(this))
    , m_sides(new QWidget)
    , m_result(new Card)
{
    auto* whole = new QVBoxLayout(this);
    whole->setContentsMargins(0, 0, 0, 0);
    whole->addWidget(m_scroll);
    auto* page = new QWidget;
    auto* column = new QVBoxLayout(page);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    m_grid = new QGridLayout;
    column->addLayout(m_grid);
    column->addStretch();
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setFocusPolicy(Qt::NoFocus);
    m_scroll->setWidget(page);

    build(m_text, tr("Text color"), u"#1f2a52"_s, tr("Pick the text color from the screen"));
    build(m_background, tr("Background color"), u"#1f2a52"_s, tr("Pick the background color from the screen"));
    auto* sides = new QVBoxLayout(m_sides);
    sides->setContentsMargins(0, 0, 0, 0);
    sides->setSpacing(gap::items());
    sides->addWidget(m_text.card);
    QPushButton* swapped = button(tr("Swap colors"), Kind::Default, Size::Default, u"arrow-up-down"_s, m_sides);
    swapped->setToolTip(tr("Swap the text and background colors"));
    connect(swapped, &QPushButton::clicked, this, &ContrastPage::swap);
    sides->addWidget(swapped, 0, Qt::AlignHCenter);
    sides->addWidget(m_background.card);

    m_result->setTitle(tr("Contrast ratio"));
    auto* top = new QHBoxLayout;
    top->setSpacing(gap::groups());
    m_ratio = new NumberLabel({}, Role::Display, m_result);
    m_words = label({}, Role::Body, Tone::Muted, m_result);
    m_words->setWordWrap(true);
    top->addWidget(m_ratio);
    top->addWidget(m_words, 1);
    m_result->body()->addLayout(top);
    m_sample = new Sample(m_result);
    m_result->body()->addWidget(m_sample);
    auto* table = new QGridLayout;
    table->setHorizontalSpacing(gap::groups());
    table->setVerticalSpacing(gap::groups());
    table->addWidget(label(u"WCAG"_s, Role::Small, Tone::Muted, m_result), 0, 0);
    table->addWidget(label(tr("Level AA"), Role::Small, Tone::Muted, m_result), 0, 1);
    table->addWidget(label(tr("Level AAA"), Role::Small, Tone::Muted, m_result), 0, 2);
    table->addWidget(hairline(m_result), 1, 0, 1, 3);
    for (int i = 0; i < 4; ++i) {
        const int row = 2 + (i / 2);
        if (i % 2 == 0) {
            table->addWidget(label(i == 0 ? tr("Normal text") : tr("Large text"), Role::Body, Tone::Text, m_result), row, 0);
        }
        auto* cell = new QHBoxLayout;
        cell->setSpacing(gap::related());
        Badge* passed = badge({}, BadgeKind::Neutral, m_result);
        m_levels.append(passed);
        cell->addWidget(passed);
        QLabel* needed = new NumberLabel(QString::number(kLevels.at(static_cast<size_t>(i))) + u":1"_s, Role::Small, m_result);
        setTone(needed, Tone::Muted);
        cell->addWidget(needed);
        cell->addStretch();
        table->addLayout(cell, row, 1 + (i % 2));
    }
    table->setColumnStretch(0, 1);
    table->setColumnStretch(1, 1);
    table->setColumnStretch(2, 1);
    // The heads and the row names stand in from the line, as in every table.
    for (const int row : {0, 2, 3}) {
        table->itemAtPosition(row, 0)->widget()->setContentsMargins(pad::row(), 0, pad::row(), 0);
    }
    m_result->body()->addLayout(table);

    connect(notifier(), &StyleNotifier::scaleChanged, this, [this] { showResult(); });
    setSmall(false);
    set(m_text, Qt::white, false, false);
    set(m_background, Qt::black, false, false);
}

ContrastPage::~ContrastPage() = default;

void ContrastPage::build(Side& side, const QString& title, const QString& example, const QString& pickTip)
{
    side.card = new Card(m_sides);
    side.field = new ColorField(title, example, m_host.colors, side.card);
    side.pick = button(tr("Pick"), Kind::Default, Size::Default, u"pipette"_s, side.card);
    side.pick->setToolTip(plainTip(pickTip));
    side.field->addWidget(side.pick);
    side.card->body()->addWidget(side.field);
    auto* rows = new QVBoxLayout;
    rows->setSpacing(gap::related());
    side.hueRow = new ChannelRow(tr("Hue"), 359, u"\u00b0"_s, side.card);
    side.saturationRow = new ChannelRow(tr("Saturation"), 100, u"%"_s, side.card);
    side.lightnessRow = new ChannelRow(tr("Lightness"), 100, u"%"_s, side.card);
    for (ChannelRow* row : {side.hueRow, side.saturationRow, side.lightnessRow}) {
        rows->addWidget(row);
        connect(row, &ChannelRow::edited, this, [this, &side] {
            side.hue = side.hueRow->value();
            side.saturation = side.saturationRow->value();
            const QColor color = QColor::fromHslF(static_cast<float>(side.hue) / 360.0F, static_cast<float>(side.saturation) / 100.0F,
                                                  static_cast<float>(side.lightnessRow->value()) / 100.0F)
                                     .toRgb();
            set(side, QColor(color.rgb()), true, false);
        });
    }
    side.card->body()->addLayout(rows);
    connect(side.field, &ColorField::edited, this, [this, &side](const QColor& color) { set(side, color, false, true); });
    connect(side.field, &ColorField::copied, this, [this](const QString& code) {
        QApplication::clipboard()->setText(code);
        showToast(window(), tr("%1 copied").arg(code));
    });
    connect(side.pick, &QPushButton::clicked, this,
            [this, &side] { m_host.pick(side.pick, [this, &side](const QColor& color) { set(side, color, false, false); }); });
}

void ContrastPage::set(Side& side, const QColor& color, bool fromSliders, bool fromField)
{
    // The ratio is defined for solid colors only.
    QColor solid = color;
    solid.setAlpha(255);
    side.color = solid;
    if (!fromSliders) {
        if (solid.hslHue() >= 0) {
            side.hue = qRound(solid.hslHueF() * 360.0F) % 360;
        }
        side.saturation = qRound(solid.hslSaturationF() * 100.0F);
        side.hueRow->setValue(side.hue);
        side.saturationRow->setValue(side.saturation);
        side.lightnessRow->setValue(qRound(solid.lightnessF() * 100.0F));
    }
    if (!fromField) {
        side.field->setColor(solid);
    }
    const auto at = [&side](double saturation, double lightness) {
        return QColor::fromHslF(static_cast<float>(side.hue) / 360.0F, static_cast<float>(saturation), static_cast<float>(lightness)).toRgb();
    };
    QGradientStops hues;
    for (int sixth = 0; sixth <= 6; ++sixth) {
        hues.append({sixth / 6.0, QColor::fromHsv((sixth * 60) % 360, 255, 255)});
    }
    const double saturation = side.saturation / 100.0;
    const double lightness = side.lightnessRow->value() / 100.0;
    side.hueRow->slider()->setPaint(hues, at(1.0, 0.5));
    side.saturationRow->slider()->setPaint({{0.0, at(0.0, lightness)}, {1.0, at(1.0, lightness)}}, solid);
    side.lightnessRow->slider()->setPaint({{0.0, Qt::black}, {0.5, at(saturation, 0.5)}, {1.0, Qt::white}}, solid);
    if (&side == &m_background && m_host.settings != nullptr) {
        m_host.settings->setContrastBackground(solid);
    }
    showResult();
}

void ContrastPage::setTextColor(const QColor& color)
{
    set(m_text, color, false, false);
}

void ContrastPage::setBackgroundColor(const QColor& color)
{
    set(m_background, color, false, false);
}

void ContrastPage::swap()
{
    const QColor text = m_text.color;
    set(m_text, m_background.color, false, false);
    set(m_background, text, false, false);
}

void ContrastPage::showResult()
{
    if (!m_text.color.isValid() || !m_background.color.isValid()) {
        return;
    }
    const double ratio = core::contrastRatio(m_text.color, m_background.color);
    m_ratio->setText(core::ratioText(ratio, 2));
    m_words->setText(ratio >= 7.0   ? tr("Easy to read at any size.")
                     : ratio >= 4.5 ? tr("Fine for text of any size at level AA.")
                     : ratio >= 3.0 ? tr("Fine for large text only.")
                                    : tr("Too close to read well. Make one color darker or lighter."));
    m_sample->setColors(m_text.color, m_background.color);
    for (qsizetype i = 0; i < m_levels.size(); ++i) {
        const bool passes = ratio >= kLevels.at(static_cast<size_t>(i));
        m_levels.at(i)->setText(passes ? tr("Passes") : tr("Fails"));
        m_levels.at(i)->setKind(passes ? BadgeKind::Success : BadgeKind::Danger);
    }
}

void ContrastPage::setSmall(bool small)
{
    m_grid->removeWidget(m_sides);
    m_grid->removeWidget(m_result);
    if (small) {
        m_grid->addWidget(m_result, 0, 0);
        m_grid->addWidget(m_sides, 1, 0);
    } else {
        m_grid->addWidget(m_sides, 0, 0, Qt::AlignTop);
        m_grid->addWidget(m_result, 0, 1, Qt::AlignTop);
    }
    m_grid->setColumnStretch(0, 1);
    m_grid->setColumnStretch(1, small ? 0 : 1);
    const int edge = small ? gap::groups() : pad::panel();
    m_grid->setContentsMargins(edge, edge, edge, edge);
    m_grid->setHorizontalSpacing(gap::groups());
    m_grid->setVerticalSpacing(gap::items());
}

} // namespace colorsmith::ui
