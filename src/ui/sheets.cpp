#include "ui/sheets.h"

#include "core/color_codes.h"
#include "core/image_colors.h"
#include "core/palette_store.h"
#include "ui/color_parts.h"
#include "ui/inputs.h"

#include <tk/ui/ui.h>

#include <QComboBox>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHelpEvent>
#include <QImageReader>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QStackedLayout>
#include <QThreadPool>
#include <QTimer>
#include <QToolTip>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;
using namespace tk::ui;

namespace colorsmith::ui {

namespace {

constexpr int kNameSheet = 420;
constexpr int kNameLength = 80;
constexpr int kMostSide = 10000;

QString tr(const char* text)
{
    return QCoreApplication::translate("colorsmith::ui::Sheets", text);
}

/// The chosen image, filling its box.
class Photo : public QWidget
{
public:
    explicit Photo(QWidget* parent)
        : QWidget(parent)
    {
        setFixedHeight(scaled(150));
    }

    void setImage(const QImage& image)
    {
        m_image = image;
        update();
    }

protected:
    void paintEvent(QPaintEvent* /*event*/) override
    {
        QPainter p(this);
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        QPainterPath shape;
        shape.addRoundedRect(rect(), radius::control, radius::control);
        paintChecks(&p, rect(), radius::control);
        p.save();
        p.setClipPath(shape);
        const QSizeF size = QSizeF(m_image.size()).scaled(rect().size(), Qt::KeepAspectRatioByExpanding);
        p.drawImage(QRectF(QPointF((width() - size.width()) / 2, (height() - size.height()) / 2), size), m_image);
        p.restore();
        p.setPen(QPen(edgeColor(), 1.0));
        p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), radius::control, radius::control);
    }

private:
    QImage m_image;
};

/// The colors found, side by side.
class ColorStrip : public QWidget
{
public:
    explicit ColorStrip(QWidget* parent)
        : QWidget(parent)
    {
        setObjectName(u"foundColors"_s);
        setFixedHeight(scaled(44));
    }

    void setColors(const QList<QColor>& colors)
    {
        m_colors = colors;
        QStringList codes;
        for (const QColor& color : colors) {
            codes.append(color.name());
        }
        setAccessibleName(tr("Colors found"));
        setAccessibleDescription(codes.join(u", "));
        update();
    }

protected:
    void paintEvent(QPaintEvent* /*event*/) override
    {
        if (m_colors.isEmpty()) {
            return;
        }
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QPainterPath shape;
        shape.addRoundedRect(rect(), radius::control, radius::control);
        for (int i = 0; i < m_colors.size(); ++i) {
            p.setClipRect(QRect(edge(i), 0, edge(i + 1) - edge(i), height()));
            p.fillPath(shape, m_colors.at(i));
        }
        p.setClipping(false);
        p.setPen(QPen(edgeColor(), 1.0));
        p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), radius::control, radius::control);
    }

    bool event(QEvent* event) override
    {
        if (event->type() == QEvent::ToolTip && !m_colors.isEmpty()) {
            const auto* help = static_cast<QHelpEvent*>(event);
            const auto count = static_cast<int>(m_colors.size());
            const int index = std::clamp(help->pos().x() * count / std::max(1, width()), 0, count - 1);
            QToolTip::showText(help->globalPos(), m_colors.at(index).name(), this);
            return true;
        }
        return QWidget::event(event);
    }

private:
    [[nodiscard]] int edge(int index) const { return static_cast<int>(index * static_cast<qint64>(width()) / m_colors.size()); }

    QList<QColor> m_colors;
};

class ImageSheet : public Sheet
{
public:
    ImageSheet(QWidget* window, std::function<QString()> another, std::function<void(const QString&, const QList<QColor>&)> done)
        : Sheet(tr("New palette from an image"), window)
        , m_another(std::move(another))
        , m_done(std::move(done))
        , m_photo(new Photo(this))
        , m_about(new ElidedLabel({}, this))
        , m_name(Field::line(tr("Name"), {}, this))
        , m_count(new NumberBox(tr("Colors, 2 to 20"), 2, 20, this))
        , m_strip(new ColorStrip(this))
        , m_busy(busyLine(tr("Finding the colors..."), false, this))
        , m_few(statusLine(State::Note, {}, {}, this))
    {
        setObjectName(u"imageSheet"_s);
        setWidthPx(480);
        setRole(m_about, Role::Small);
        setTone(m_about, Tone::Muted);
        m_about->setElideMode(Qt::ElideMiddle);
        body()->addWidget(m_photo);
        body()->addWidget(m_about);
        m_name->lineEdit()->setMaxLength(kNameLength);
        m_count->setValue(8);
        auto* count = new Field(tr("Colors, 2 to 20"), m_count, this);
        count->setFixedWidth(scaled(130));
        auto* row = new QHBoxLayout;
        row->setSpacing(gap::items());
        row->addWidget(m_name, 1, Qt::AlignTop);
        row->addWidget(count, 0, Qt::AlignTop);
        body()->addLayout(row);

        auto* found = new QVBoxLayout;
        found->setSpacing(gap::small());
        found->addWidget(label(tr("Colors found"), Role::Small, Tone::Muted, this));
        auto* place = new QWidget(this);
        place->setFixedHeight(m_strip->height());
        m_place = new QStackedLayout(place);
        m_place->setContentsMargins(0, 0, 0, 0);
        m_place->addWidget(m_strip);
        m_place->addWidget(m_busy);
        found->addWidget(place);
        m_few->hide();
        found->addWidget(m_few);
        body()->addLayout(found);

        setFoot(tr("Create palette"));
        QPushButton* other = button(tr("Another image..."), Kind::Default, Size::Default, {}, this);
        addFootLead(other);

        m_late.setSingleShot(true);
        m_late.setInterval(250);
        connect(&m_late, &QTimer::timeout, this, [this] { m_place->setCurrentWidget(m_busy); });
        connect(m_count, &QSpinBox::valueChanged, this, [this] { find(); });
        connect(m_name->lineEdit(), &QLineEdit::textChanged, this, [this] { refresh(); });
        connect(m_name->lineEdit(), &QLineEdit::returnPressed, this, [this] { create(); });
        connect(primaryButton(), &QPushButton::clicked, this, [this] { create(); });
        connect(&m_watcher, &QFutureWatcherBase::finished, this, [this] { arrived(); });
        connect(other, &QPushButton::clicked, this, [this] {
            const QPointer<ImageSheet> alive(this);
            const QString path = m_another();
            if (alive == nullptr || path.isEmpty()) {
                return;
            }
            QString error;
            if (const QImage image = readImage(path, &error); !image.isNull()) {
                use(path, image);
            } else {
                setFootLine(State::Error, error);
            }
        });
    }

    void use(const QString& path, const QImage& image)
    {
        m_image = image;
        m_photo->setImage(image);
        const QFileInfo file(path);
        const QSize size(image.text(u"width"_s).toInt(), image.text(u"height"_s).toInt());
        m_about->setText(u"%1, %2 x %3"_s.arg(file.fileName()).arg(size.width()).arg(size.height()));
        m_name->lineEdit()->setText(file.completeBaseName().left(kNameLength));
        find();
    }

private:
    void find()
    {
        m_colors.clear();
        m_late.start();
        const QImage image = m_image;
        const int count = m_count->value();
        // Only the last answer counts: setFuture forgets the one before.
        auto promise = std::make_shared<QPromise<QList<QColor>>>();
        m_watcher.setFuture(promise->future());
        promise->start();
        QThreadPool::globalInstance()->start([promise, image, count] {
            promise->addResult(core::colorsOf(image, count));
            promise->finish();
        });
        refresh();
    }

    void arrived()
    {
        if (m_watcher.future().resultCount() == 0) {
            return;
        }
        m_late.stop();
        m_colors = m_watcher.result();
        m_strip->setColors(m_colors);
        m_place->setCurrentWidget(m_strip);
        const auto count = static_cast<int>(m_colors.size());
        const bool few = count < m_count->value();
        m_few->setVisible(few);
        if (few) {
            m_few->setText(count == 0   ? tr("This image is see-through and has no colors.")
                           : count == 1 ? tr("This image has only 1 color.")
                                        : tr("This image has only %1 different colors.").arg(count));
        }
        refresh();
    }

    void refresh()
    {
        const bool named = !m_name->lineEdit()->text().trimmed().isEmpty();
        primaryButton()->setEnabled(named && !m_colors.isEmpty());
        setFootLine(State::Note, named ? QString() : tr("Type a name."));
    }

    void create()
    {
        if (!primaryButton()->isEnabled()) {
            return;
        }
        const QString name = m_name->lineEdit()->text().trimmed();
        const QList<QColor> colors = m_colors;
        const auto done = m_done;
        finish(true);
        done(name, colors);
    }

    std::function<QString()> m_another;
    std::function<void(const QString&, const QList<QColor>&)> m_done;
    QImage m_image;
    QList<QColor> m_colors;
    Photo* m_photo;
    ElidedLabel* m_about;
    Field* m_name;
    NumberBox* m_count;
    ColorStrip* m_strip;
    QWidget* m_busy;
    QStackedLayout* m_place = nullptr;
    StatusLine* m_few;
    QTimer m_late;
    QFutureWatcher<QList<QColor>> m_watcher;
};

} // namespace

Sheet* askName(QWidget* window, const NameQuestion& question, std::function<void(const QString&)> done)
{
    auto* sheet = new Sheet(question.title, window);
    sheet->setObjectName(u"nameSheet"_s);
    sheet->setWidthPx(kNameSheet);
    Field* field = Field::line(tr("Name"), question.example, sheet);
    QLineEdit* edit = field->lineEdit();
    edit->setMaxLength(kNameLength);
    edit->setText(question.value);
    if (!question.help.isEmpty()) {
        field->setHelp(question.help);
    }
    sheet->body()->addWidget(field);
    QPushButton* go = sheet->setFoot(question.action).primary;
    const auto refresh = [sheet, edit, go, missing = question.missing] {
        const bool named = !edit->text().trimmed().isEmpty() || missing.isEmpty();
        go->setEnabled(named);
        sheet->setFootLine(State::Note, named ? QString() : missing);
    };
    const auto accept = [sheet, edit, go, done = std::move(done)] {
        if (!go->isEnabled()) {
            return;
        }
        const QString name = edit->text().simplified();
        sheet->finish(true);
        done(name);
    };
    QObject::connect(edit, &QLineEdit::textChanged, sheet, refresh);
    QObject::connect(edit, &QLineEdit::returnPressed, sheet, accept);
    QObject::connect(go, &QPushButton::clicked, sheet, accept);
    refresh();
    sheet->open(window);
    edit->selectAll();
    edit->setFocus();
    return sheet;
}

QImage readImage(const QString& path, QString* error)
{
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QString name = QFileInfo(path).fileName();
    const QSize full = reader.size();
    // More than this is never looked at, and a photo opens faster read small.
    if (full.isValid() && std::max(full.width(), full.height()) > 1200) {
        reader.setScaledSize(full.scaled(1200, 1200, Qt::KeepAspectRatio));
    }
    QImage image = reader.read();
    if (image.isNull()) {
        *error = reader.error() == QImageReader::UnsupportedFormatError ? tr("%1 is not an image ColorSmith can read.").arg(name)
                 : reader.error() == QImageReader::FileNotFoundError || reader.error() == QImageReader::DeviceError
                     ? tr("%1 could not be opened.").arg(name)
                     : tr("%1 is damaged and cannot be read.").arg(name);
        return {};
    }
    QSize said = full.isValid() ? full : image.size();
    if (reader.transformation().testFlag(QImageIOHandler::TransformationRotate90)) {
        said.transpose();
    }
    image.setText(u"width"_s, QString::number(said.width()));
    image.setText(u"height"_s, QString::number(said.height()));
    return image;
}

Sheet* askImagePalette(QWidget* window, const QString& path, const QImage& image, std::function<QString()> another,
                       std::function<void(const QString&, const QList<QColor>&)> done)
{
    auto* sheet = new ImageSheet(window, std::move(another), std::move(done));
    sheet->use(path, image);
    sheet->open(window);
    return sheet;
}

Sheet* askPaletteFor(QWidget* window, const core::PaletteStore& store, const QString& skip, const QColor& color, const QString& name,
                     std::function<void(const QString&)> done)
{
    auto* sheet = new Sheet(tr("Add to another palette"), window);
    sheet->setObjectName(u"addToSheet"_s);
    sheet->setWidthPx(kNameSheet);
    auto* chip = new Chip(28, sheet);
    chip->setColor(color);
    auto* row = new QHBoxLayout;
    row->setSpacing(gap::items());
    row->addWidget(chip);
    row->addWidget(new ElidedLabel(u"%1, %2"_s.arg(name, core::codeOf(color, u"hex"_s)), sheet), 1);
    sheet->body()->addLayout(row);
    Field* field = Field::combo(tr("Palette"), {}, sheet);
    for (const core::Palette& palette : store.all()) {
        if (palette.kind == core::PaletteKind::Own && palette.id != skip) {
            field->comboBox()->addItem(palette.name, palette.id);
        }
    }
    sheet->body()->addWidget(field);
    QPushButton* go = sheet->setFoot(tr("Add color")).primary;
    QObject::connect(go, &QPushButton::clicked, sheet, [sheet, field, done = std::move(done)] {
        const QString id = field->comboBox()->currentData().toString();
        sheet->finish(true);
        done(id);
    });
    sheet->open(window);
    return sheet;
}

Sheet* askImageSize(QWidget* window, std::function<void(const QSize&)> done)
{
    struct Preset
    {
        QString name;
        QSize size;
    };
    const QList<Preset> presets{
        {tr("Full HD"), {1920, 1080}},
        {tr("4K"), {3840, 2160}},
        {tr("Instagram post"), {1080, 1080}},
        {tr("Instagram story"), {1080, 1920}},
        {tr("X (Twitter) header"), {1500, 500}},
        {tr("Facebook cover"), {820, 312}},
        {tr("YouTube thumbnail"), {1280, 720}},
        {tr("Square"), {512, 512}},
        {tr("Square"), {1024, 1024}},
        {tr("Square"), {2048, 2048}},
    };
    auto* sheet = new Sheet(tr("Save gradient as an image"), window);
    sheet->setObjectName(u"exportSheet"_s);
    sheet->setWidthPx(440);
    Field* size = Field::combo(tr("Size"), {}, sheet);
    for (const Preset& preset : presets) {
        size->comboBox()->addItem(u"%1, %2 x %3"_s.arg(preset.name).arg(preset.size.width()).arg(preset.size.height()), preset.size);
    }
    size->comboBox()->addItem(tr("Custom"));
    sheet->body()->addWidget(size);
    auto* own = new QWidget(sheet);
    auto* column = new QVBoxLayout(own);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(gap::related());
    auto* row = new QHBoxLayout;
    row->setSpacing(gap::items());
    auto* width = new NumberBox(tr("Width"), 1, kMostSide, own);
    auto* height = new NumberBox(tr("Height"), 1, kMostSide, own);
    width->setValue(1920);
    height->setValue(1080);
    for (NumberBox* box : {width, height}) {
        box->setSuffix(u" px"_s);
        row->addWidget(new Field(box->accessibleName(), box, own));
    }
    column->addLayout(row);
    column->addWidget(label(tr("Up to 10000 px a side."), Role::Small, Tone::Muted, own));
    own->hide();
    sheet->body()->addWidget(own);
    QObject::connect(size->comboBox(), &QComboBox::currentIndexChanged, sheet,
                     [sheet, own, list = size->comboBox()] {
                         own->setVisible(!list->currentData().isValid());
                         sheet->updateGeometry();
                     });
    QPushButton* go = sheet->setFoot(tr("Save...")).primary;
    QObject::connect(go, &QPushButton::clicked, sheet, [=, done = std::move(done)] {
        const QVariant preset = size->comboBox()->currentData();
        const QSize wanted = preset.isValid() ? preset.toSize() : QSize(width->value(), height->value());
        sheet->finish(true);
        done(wanted);
    });
    sheet->open(window);
    return sheet;
}

QString fileNameFrom(const QString& name)
{
    static const QRegularExpression unfit(u"[\\\\/:*?\"<>|\\x00-\\x1f]+"_s);
    QString safe = name;
    safe.replace(unfit, u" "_s);
    safe = safe.simplified();
    return safe.isEmpty() ? tr("Palette") : safe.left(100);
}

} // namespace colorsmith::ui
