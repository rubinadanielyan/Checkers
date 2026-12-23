#include "board.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <cmath>
#include <QTimer>
#include <QVariantAnimation>
#include <algorithm>

Board::Board(QWidget* parent) : QWidget(parent) {
    setMinimumSize(400, 400);
    setCursor(Qt::PointingHandCursor);
    setObjectName("board");
}

QRectF Board::grid() const {
    const double side = std::max(8, std::min(width(), height()) - 48);
    return {(width() - side) / 2.0, (height() - side) / 2.0, side, side};
}

// Qary vercnelis cuyc enq talis ++. Sa miayn tesq e, hashivy chi poxvum.
void Board::captureEffect(int square) {
    if (square < 0) return;
    spark = square;
    const int id = ++sparkId;
    update();
    QTimer::singleShot(440, this, [this, id] {
        if (sparkId == id) { spark = -1; update(); }
    });
}

// Damka darnalu pahin voskeguyn oghaky mek angam mecacnum enq.
void Board::crownEffect(int square) {
    const int id = ++crownId;
    crowned = square;
    crownProgress = 0;
    auto* effect = new QVariantAnimation(this);
    effect->setObjectName("crownPulse");
    effect->setDuration(720);
    effect->setStartValue(0.0);
    effect->setEndValue(1.0);
    connect(effect, &QVariantAnimation::valueChanged, this, [this, id](const QVariant& value) {
        if (id != crownId) return;
        crownProgress = value.toDouble();
        update();
    });
    connect(effect, &QVariantAnimation::finished, this, [this, id] {
        if (id == crownId) clearCrownEffect();
    });
    effect->start(QAbstractAnimation::DeleteWhenStopped);
    update();
}

void Board::clearCrownEffect() {
    ++crownId;
    crowned = -1;
    update();
}

// Payti manr gcery amen vandakum mi qich tarber en.
static void grain(QPainter& p, const QRectF& r, int seed, bool dark) {
    p.save();
    p.setClipRect(r, Qt::IntersectClip);
    for (int i = 0; i < 18; ++i) {
        const double x = r.left() + r.width() * (i + .5) / 18;
        const double sway = std::sin(i * 2.1 + seed) * r.width() * .055;
        const int alpha = 7 + ((i * 11 + seed) % 13);
        p.setPen(QPen(i % 3 == 0 ? QColor(255, 240, 202, alpha + (dark ? 6 : 0))
                                  : QColor(54, 36, 19, alpha), .8));
        QPainterPath line;
        line.moveTo(x - sway, r.top() - 2);
        line.cubicTo(x + sway, r.top() + r.height()*.28,
                     x - 2*sway, r.top() + r.height()*.65, x + sway, r.bottom() + 2);
        p.drawPath(line);
    }
    p.restore();
}

static void crownStamp(QPainter& p, const QPointF& center, double s, const QColor& ink) {
    p.save();
    p.translate(center);
    p.scale(s / 100, s / 100);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(ink, 2.05, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    QPainterPath crown;
    crown.moveTo(-17, 8);
    crown.cubicTo(-27, -8, -20, -19, -11, -12);
    crown.cubicTo(-7, -19, -3, -17, 0, -10);
    crown.cubicTo(3, -17, 7, -19, 11, -12);
    crown.cubicTo(20, -19, 27, -8, 17, 8);
    crown.closeSubpath();
    p.drawPath(crown);
    p.drawRoundedRect(QRectF(-17, 8, 34, 7), 2, 2);
    p.drawLine(QPointF(-14, 12), QPointF(14, 12));
    p.drawLine(QPointF(0, -17), QPointF(0, 5));
    p.drawLine(QPointF(-4, -20), QPointF(4, -20));
    p.drawLine(QPointF(0, -24), QPointF(0, -17));
    for (int i : {-11, 0, 11}) p.drawEllipse(QPointF(i, 3), 1.5, 1.5);
    p.restore();
}

void Board::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF g = grid();
    const double s = g.width() / 8;
    const QColor gold("#ffdf98");
    const QRectF frame = g.adjusted(-22, -22, 22, 22);
    QLinearGradient rim(frame.topLeft(), frame.bottomRight());
    rim.setColorAt(0, QColor("#795b3d"));
    rim.setColorAt(.5, QColor("#543923"));
    rim.setColorAt(1, QColor("#382719"));
    p.setPen(QPen(QColor("#25170e"), 2));
    p.setBrush(rim);
    p.drawRoundedRect(frame, 7, 7);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor("#a78156"), 1));
    p.drawRoundedRect(frame.adjusted(4, 4, -4, -4), 5, 5);
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            const bool dark = (row + col) % 2 == 0;
            const QRectF square(g.left() + col*s, g.top() + (7-row)*s, s, s);
            QLinearGradient wood(square.topLeft(), square.bottomRight());
            wood.setColorAt(0, QColor(dark ? "#85664a" : "#eee0c0"));
            wood.setColorAt(1, QColor(dark ? "#5b412b" : "#d3ba90"));
            p.fillRect(square, wood);
            grain(p, square, (row*13 + col*7) % 31, dark);
        }
    }
    // Cuyc enq talis taxtaki mejteghi calqvacqi gicy.
    p.setPen(QPen(QColor("#302014"), 2.1));
    p.drawLine(QPointF(frame.left()+4, g.center().y()), QPointF(frame.right()-4, g.center().y()));
    p.setPen(QPen(QColor(255, 227, 174, 105), .9));
    p.drawLine(QPointF(frame.left()+4, g.center().y()+1.5), QPointF(frame.right()-4, g.center().y()+1.5));

    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            const int index = row * 8 + col;
            const QRectF square(g.left() + col*s, g.top() + (7-row)*s, s, s);
            const QPointF mid = square.center();
            const char piece = pieces.at(index);
            if (piece != '.') {
                const bool walnut = piece == 'r' || piece == 'R';
                const bool king = piece == 'R' || piece == 'W';
                const double rad = s * .36;
                const double lift = s * (king ? .085 : .035);
                const QPointF face = mid - QPointF(0, lift);
                const QColor edge(walnut ? "#32160e" : "#6c4b2d");
                const QColor side(walnut ? "#54301e" : "#a68154");
                const QColor carved(walnut ? "#e6bb84" : "#432b18");
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(25, 12, 4, 130));
                p.drawEllipse(mid + QPointF(s*.035, s*.095), rad * 1.06, rad);
                p.setPen(QPen(edge, 1.2));
                p.setBrush(side);
                p.drawEllipse(mid + QPointF(0, s*.055), rad, rad);
                if (king) {
                    p.setPen(QPen(gold, 1.5));
                    p.drawEllipse(mid, rad, rad);
                }
                QRadialGradient stain(face - QPointF(rad*.3, rad*.38), rad*1.36);
                stain.setColorAt(0, QColor(walnut ? "#a77450" : "#f1e3bf"));
                stain.setColorAt(1, QColor(walnut ? "#673822" : "#c9a777"));
                p.setPen(QPen(edge, 1.2));
                p.setBrush(stain);
                p.drawEllipse(face, rad, rad);
                p.setBrush(Qt::NoBrush);
                p.setPen(QPen(QColor(walnut ? "#bc875e" : "#fff0ce"), 1.1));
                p.drawEllipse(face, rad*.88, rad*.88);
                p.setPen(QPen(edge, .9));
                p.drawEllipse(face, rad*.72, rad*.72);
                crownStamp(p, face, s, king ? (walnut ? gold : QColor("#65350e")) : carved);
                if (king) {
                    p.setPen(QPen(QColor("#352317"), 1));
                    p.setBrush(gold);
                    const QPointF badge = face + QPointF(rad*.64, rad*.68);
                    const double d = s*.075;
                    QPolygonF gem;
                    gem << badge + QPointF(0, -d) << badge + QPointF(d, 0)
                        << badge + QPointF(0, d) << badge + QPointF(-d, 0);
                    p.drawPolygon(gem);
                    p.setBrush(Qt::NoBrush);
                    p.setPen(QPen(gold, 2));
                    p.drawEllipse(face, rad*.85, rad*.85);
                }
                if (index == selected) {
                    p.setPen(QPen(gold, 2.5));
                    p.drawEllipse(face, rad+3, rad+3);
                }
            }
            for (const auto& move : moves) if (move.from == selected && move.to == index) {
                p.setPen(QPen(QColor("#311c0e"), 1));
                p.setBrush(gold);
                p.drawEllipse(mid, s*.10, s*.10);
            }
            if (crowned == index && (piece == 'R' || piece == 'W')) {
                const double radius = s * (.29 + .19*crownProgress);
                QColor glow = gold;
                glow.setAlphaF(1.0 - crownProgress);
                p.setBrush(Qt::NoBrush);
                p.setPen(QPen(glow, 3));
                p.drawEllipse(mid, radius, radius);
                for (int n = 0; n < 4; ++n) {
                    const double angle = n * 1.5707963 + .78;
                    const QPointF dot = mid + QPointF(std::cos(angle), std::sin(angle)) * radius;
                    p.drawLine(dot-QPointF(3,0), dot+QPointF(3,0));
                    p.drawLine(dot-QPointF(0,3), dot+QPointF(0,3));
                }
            }
            if (spark == index) {
                QFont f = p.font(); f.setBold(true); f.setPixelSize(int(s*.46));
                p.setFont(f);
                p.setPen(QColor("#382012"));
                p.drawText(square.translated(1, 1), Qt::AlignCenter, "++");
                p.setPen(gold);
                p.drawText(square, Qt::AlignCenter, "++");
            }
        }
    }
    QFont axis = p.font();
    axis.setFamily("Georgia"); axis.setPixelSize(13); axis.setBold(true);
    p.setFont(axis);
    for (int i = 0; i < 8; ++i) {
        const QRectF file(g.left()+i*s, g.bottom(), s, 20);
        const QRectF rank(g.left()-22, g.bottom()-(i+1)*s, 21, s);
        p.setPen(QColor("#2d1b11"));
        p.drawText(file.translated(0, 1), Qt::AlignCenter, QChar('A'+i));
        p.drawText(rank.translated(0, 1), Qt::AlignCenter, QString::number(i+1));
        p.setPen(QColor("#e2c293"));
        p.drawText(file, Qt::AlignCenter, QChar('A'+i));
        p.drawText(rank, Qt::AlignCenter, QString::number(i+1));
    }
}

void Board::mousePressEvent(QMouseEvent* event) {
    const auto g = grid();
    if (event->button() != Qt::LeftButton || !g.contains(event->position())) return;
    const double s = g.width() / 8;
    const int col = int((event->position().x() - g.left()) / s);
    const int screenRow = int((event->position().y() - g.top()) / s);
    if (col >= 0 && col < 8 && screenRow >= 0 && screenRow < 8 && selectedSquare)
        selectedSquare((7-screenRow)*8+col);
}
