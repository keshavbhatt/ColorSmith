#include "ui/mixer.h"

#include "core/color_codes.h"
#include "ui/color_parts.h"
#include "ui/inputs.h"

#include <tk/ui/ui.h>

#include <QBoxLayout>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTimer>
#include <QToolButton>

using namespace Qt::StringLiterals;
using namespace tk::ui;

namespace colorsmith::ui {

namespace {

constexpr int kErrorPause = 900;
constexpr int kFormatWidth = 150;
constexpr int kEyeHeight = 214;
constexpr int kEyeHeightSmall = 150;

} // namespace

Mixer::Mixer(QWidget* parent)
    : Card(parent)
    , m_mix(new QWidget(this))
    , m_mixRow(new QBoxLayout(QBoxLayout::LeftToRight, m_mix))
    , m_pair(new ColorPair(m_mix))
    , m_plane(new ColorPlane(m_mix))
    , m_byEye(new QWidget(m_mix))
    , m_strip(new BrightnessStrip(m_byEye))
    , m_alone(new ColorPair(this))
    , m_formatField(Field::combo(tr("Format"), {}, this))
    , m_format(m_formatField->comboBox())
    , m_codeField(Field::line(tr("Color code"), {}, this))
    , m_code(m_codeField->lineEdit())
    , m_error(statusLine(State::Error, {}, {}, this))
    , m_pause(new QTimer(this))
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    // ---- by its parts ----
    auto* left = new QVBoxLayout;
    left->setSpacing(gap::groups());
    auto* rows = new QVBoxLayout;
    rows->setSpacing(gap::related());
    for (const QString& name : {tr("Red"), tr("Green"), tr("Blue"), tr("Opacity")}) {
        auto* row = new ChannelRow(name, 255, {}, m_mix);
        connect(row, &ChannelRow::edited, this, [this] {
            change(QColor(m_parts.at(0)->value(), m_parts.at(1)->value(), m_parts.at(2)->value(), m_parts.at(3)->value()), From::Parts);
        });
        m_parts.append(row);
        rows->addWidget(row);
    }
    m_solid = iconButton(u"undo-2"_s, tr("Make the color solid again"), {}, Kind::Flat, Size::Default, m_mix);
    m_parts.constLast()->addWidget(m_solid);
    connect(m_solid, &QToolButton::clicked, this, [this] {
        QColor solid = m_color;
        solid.setAlpha(255);
        change(solid, From::Parts);
    });
    left->addLayout(rows);
    left->addStretch();
    left->addWidget(m_pair);

    // ---- by eye ----
    m_brightnessReset = iconButton(u"undo-2"_s, tr("Back to the original brightness"), {}, Kind::Flat, Size::Default, m_byEye);
    auto* right = new QHBoxLayout(m_byEye);
    right->setContentsMargins(0, 0, 0, 0);
    right->setSpacing(gap::items());
    right->addWidget(m_plane, 1);
    auto* bright = new QVBoxLayout;
    bright->setSpacing(gap::related());
    bright->addWidget(m_strip, 1, Qt::AlignHCenter);
    bright->addWidget(m_brightnessReset, 0, Qt::AlignHCenter);
    right->addLayout(bright);
    connect(m_plane, &ColorPlane::picked, this, [this](const QColor& picked) {
        QColor color = picked;
        color.setAlpha(m_color.alpha());
        change(color, From::Plane);
    });
    connect(m_strip, &BrightnessStrip::moved, this, [this](int value) {
        change(QColor::fromHsv(m_plane->hue(), m_plane->saturation(), value, m_color.alpha()).toRgb(), From::Brightness);
    });
    connect(m_brightnessReset, &QToolButton::clicked, this, [this] {
        QColor color = m_original;
        color.setAlpha(m_color.alpha());
        change(color, From::Parts);
    });

    m_mixRow->setContentsMargins(0, 0, 0, 0);
    m_mixRow->setSpacing(gap::sections());
    m_mixRow->addLayout(left, 1);
    m_mixRow->addWidget(m_byEye, 1);
    body()->addWidget(m_mix);

    // ---- as a code ----
    m_alone->setAlone(true);
    m_format->setObjectName(u"format"_s);
    for (const core::Format& format : core::formats()) {
        m_format->addItem(format.name, format.id);
    }
    m_code->setObjectName(u"code"_s);
    setRole(m_code, Role::Mono);
    m_copy = new FoldingButton(u"copy"_s, tr("Copy"), tr("Copy the color code"), QKeySequence::Copy, Kind::Default, this);
    m_fold = iconButton(u"chevron-up"_s, tr("Hide the sliders"), {}, Kind::Flat, Size::Default, this);
    m_fold->setObjectName(u"fold"_s);
    auto* line = new QHBoxLayout;
    line->setSpacing(gap::items());
    line->addWidget(m_alone, 0, Qt::AlignBottom);
    line->addWidget(m_formatField, 0, Qt::AlignBottom);
    line->addWidget(m_codeField, 1, Qt::AlignBottom);
    line->addWidget(m_copy, 0, Qt::AlignBottom);
    line->addWidget(m_fold, 0, Qt::AlignBottom);
    body()->addLayout(line);
    m_error->hide();
    body()->addWidget(m_error);
    m_pause->setSingleShot(true);
    m_pause->setInterval(kErrorPause);

    connect(m_format, &QComboBox::currentIndexChanged, this, [this] {
        showCode();
        Q_EMIT formatChanged(format());
    });
    connect(m_code, &QLineEdit::textEdited, this, [this] { readTyped(false); });
    connect(m_code, &QLineEdit::editingFinished, this, [this] { readTyped(true); });
    connect(m_pause, &QTimer::timeout, this, [this] { setWrong(!core::readCode(m_code->text())); });
    connect(m_copy, &FoldingButton::clicked, this, &Mixer::copyAsked);
    connect(m_fold, &QToolButton::clicked, this, &Mixer::foldAsked);
    connect(notifier(), &StyleNotifier::scaleChanged, this, &Mixer::arrange);
    arrange();
    change(QColor(0xE0, 0x40, 0x7B), From::Outside, false);
}

Mixer::~Mixer() = default;

QString Mixer::format() const
{
    return m_format->currentData().toString();
}

void Mixer::setFormat(const QString& id)
{
    if (const int index = m_format->findData(id); index >= 0) {
        m_format->setCurrentIndex(index);
    }
}

QString Mixer::code() const
{
    return core::codeOf(m_color, format());
}

void Mixer::setColor(const QColor& color)
{
    if (color.isValid()) {
        change(color.toRgb(), From::Outside);
    }
}

void Mixer::change(const QColor& color, From from, bool tell)
{
    const bool changed = color != m_color;
    m_color = color;
    if (from != From::Brightness) {
        m_original = color;
    }
    m_parts.at(0)->setValue(color.red());
    m_parts.at(1)->setValue(color.green());
    m_parts.at(2)->setValue(color.blue());
    m_parts.at(3)->setValue(color.alpha());
    paintTracks();
    m_solid->setEnabled(color.alpha() < 255);
    // Dark colors have few steps of hue left in their numbers: while only the brightness changes,
    // the hue and saturation it began with stay.
    m_plane->setColor(from == From::Brightness ? m_original : color);
    m_strip->setColor(m_plane->hue(), m_plane->saturation(), color.value());
    m_brightnessReset->setEnabled(color.rgb() != m_original.rgb());
    m_pair->setColors(color, m_original);
    m_alone->setColors(color, color);
    if (from != From::Code) {
        showCode();
    }
    if (tell && changed) {
        Q_EMIT colorChanged(color);
    }
}

void Mixer::paintTracks()
{
    QColor solid = m_color;
    solid.setAlpha(255);
    const auto paint = [&](int part, void (QColor::*set)(int)) {
        QColor least = solid;
        QColor most = solid;
        (least.*set)(0);
        (most.*set)(255);
        m_parts.at(part)->slider()->setPaint({{0.0, least}, {1.0, most}}, solid);
    };
    paint(0, &QColor::setRed);
    paint(1, &QColor::setGreen);
    paint(2, &QColor::setBlue);
    paint(3, &QColor::setAlpha);
}

void Mixer::showCode()
{
    m_pause->stop();
    m_code->setText(code());
    m_code->setCursorPosition(0);
    setWrong(false);
}

void Mixer::readTyped(bool finished)
{
    const auto read = core::readCode(m_code->text());
    m_pause->stop();
    if (!read) {
        if (finished) {
            setWrong(true);
        } else {
            m_pause->start();
        }
        return;
    }
    setWrong(false);
    if (finished) {
        if (core::codeOf(m_color, read->format) != m_code->text()) {
            change(read->color, From::Code);
            showCode();
        }
        return;
    }
    if (const int index = m_format->findData(read->format); index != m_format->currentIndex()) {
        const QSignalBlocker quiet(m_format);
        m_format->setCurrentIndex(index);
        Q_EMIT formatChanged(format());
    }
    change(read->color, From::Code);
}

void Mixer::setWrong(bool wrong)
{
    m_wrong = wrong;
    const QString words = wrong ? tr("This is not a color code. Try #e0407b or rgb(224, 64, 123).") : QString();
    m_error->setText(words);
    m_error->setVisible(wrong);
    m_code->setAccessibleDescription(words);
    markWrong(m_code, wrong);
    m_copy->setEnabled(!wrong);
}

void Mixer::setFolded(bool folded)
{
    m_folded = folded;
    arrange();
}

int Mixer::foldedAway() const
{
    return qRound(m_mix->sizeHint().height() / textScale()) - m_extra;
}

void Mixer::setSmall(bool small)
{
    m_small = small;
    arrange();
}

void Mixer::setExtra(int px)
{
    m_extra = px;
    arrange();
}

void Mixer::arrange()
{
    m_mix->setVisible(!m_folded);
    m_mixRow->setDirection(m_small ? QBoxLayout::BottomToTop : QBoxLayout::LeftToRight);
    m_mixRow->setSpacing(m_small ? gap::groups() : gap::sections());
    m_byEye->setFixedHeight(scaled((m_small ? kEyeHeightSmall : kEyeHeight) + m_extra));
    m_alone->setVisible(m_folded);
    m_formatField->labelWidget()->setVisible(!m_folded);
    m_codeField->labelWidget()->setVisible(!m_folded);
    const int format = m_folded ? (m_small ? 90 : 130) : kFormatWidth;
    m_formatField->setFixedWidth(scaled(format));
    m_copy->setFolded(m_folded && m_small);
    const QString tip = m_folded ? tr("Show the sliders") : tr("Hide the sliders");
    setButtonIcon(m_fold, m_folded ? u"chevron-down"_s : u"chevron-up"_s);
    m_fold->setToolTip(tipWithKey(tip, Qt::CTRL | Qt::Key_M));
    m_fold->setAccessibleName(tip);
    const int edge = m_small ? gap::groups() : pad::card();
    body()->setContentsMargins(edge, edge, edge, edge);
}

} // namespace colorsmith::ui
