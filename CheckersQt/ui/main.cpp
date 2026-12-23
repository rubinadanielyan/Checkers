#include "backendclient.h"
#include <QApplication>
#include <QDateTime>
#include <QFile>
#include <QLineEdit>
#include <QFileDialog>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QIcon>
#include <QPixmap>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QEvent>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QSaveFile>
#include <QStackedWidget>
#include <QTimer>
#include <algorithm>

class ResultShade : public QWidget {
public:
    using QWidget::QWidget;
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.fillRect(rect(), QColor(13, 8, 7, 153));
    }
};

class ResultMedallion : public QWidget {
public:
    explicit ResultMedallion(QWidget* parent = nullptr) : QWidget(parent) {
        setFixedSize(132, 84);
    }
    bool bright = true;
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QPointF mid(width()/2.0, 39);
        const QColor light(bright ? "#ffe3a1" : "#d89976");
        const QColor dark(bright ? "#654025" : "#48251a");
        p.setPen(QPen(dark, 1.8));
        p.setBrush(QColor(bright ? "#8a6137" : "#5a3022"));
        p.drawEllipse(mid + QPointF(0, 5), 32, 32);
        QRadialGradient face(mid-QPointF(7,9), 43);
        face.setColorAt(0, QColor(bright ? "#fff0bf" : "#bb805e"));
        face.setColorAt(1, QColor(bright ? "#b48443" : "#714330"));
        p.setBrush(face);
        p.drawEllipse(mid, 32, 32);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(light, 2));
        p.drawEllipse(mid, 27, 27);
        QPolygonF crown;
        crown << mid+QPointF(-15,-8) << mid+QPointF(-8,-2)
              << mid+QPointF(0,-15) << mid+QPointF(8,-2)
              << mid+QPointF(15,-8) << mid+QPointF(12,8)
              << mid+QPointF(-12,8);
        p.setPen(QPen(bright ? dark : light, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolygon(crown);
        p.drawLine(mid+QPointF(-10,12), mid+QPointF(10,12));
        if (bright) {
            p.setPen(QPen(light, 2.5, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(18, 17, 24, 23); p.drawLine(13, 30, 21, 33);
            p.drawLine(114, 17, 108, 23); p.drawLine(119, 30, 111, 33);
        }
    }
};

class Window : public QWidget {
public:
    Window() {
        setWindowTitle("Checkers | C++");
        setWindowIcon(QIcon(":/ui/assets/checkers-logo.png"));
        resize(1000, 740);
        setMinimumSize(830, 650);
        setStyleSheet(R"(
          QWidget { background:#251d1d; color:#f1dfca; font-family:"Segoe UI"; font-size:15px; }
          QLabel#caption { color:#d3a66d; font-weight:bold; letter-spacing:2px; }
          QLabel#title { font-size:34px; font-weight:bold; }
          QLabel#stone { background:transparent; }
          QLabel#clock { font-size:33px; font-weight:bold; color:#f4deb5; }
          QLabel#card { background:#352728; border:1px solid #624642; padding:11px; border-radius:9px; }
          QPushButton { background:#403030; border:1px solid #745046; border-radius:9px; padding:10px 16px; }
          QPushButton:hover { background:#543939; border-color:#dda665; }
          QPushButton:disabled { color:#98857b; background:#312626; }
          QPushButton#primary { color:#2c1d1d; background:#e7bd81; font-weight:bold; }
          QPushButton#primary:hover { background:#f3cb94; }
          QListWidget { background:#302424; border:1px solid #67484a; border-radius:9px; padding:5px; }
          QLineEdit { background:#403030; border:1px solid #745046; padding:8px; }
        )");
        pages = new QStackedWidget;
        auto* outer = new QVBoxLayout(this);
        outer->setContentsMargins(0, 0, 0, 0);
        outer->addWidget(pages);
        makeMenu();
        makeGame();
        auto* timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this] { tick(); });
        timer->start(140);
        refresh("match", false);
        showMenu();
        auto* fade = new QGraphicsOpacityEffect(stone);
        stone->setGraphicsEffect(fade);
        auto* intro = new QPropertyAnimation(fade, "opacity", stone);
        intro->setDuration(590);
        intro->setStartValue(0.08);
        intro->setEndValue(1.0);
        intro->start(QAbstractAnimation::DeleteWhenStopped);
        QTimer::singleShot(0, this, [this] {
            const QPoint stop = stone->pos();
            auto* slide = new QPropertyAnimation(stone, "pos", stone);
            slide->setDuration(590);
            slide->setStartValue(stop - QPoint(0, 16));
            slide->setEndValue(stop);
            slide->setEasingCurve(QEasingCurve::OutCubic);
            slide->start(QAbstractAnimation::DeleteWhenStopped);
        });
        QTimer::singleShot(650, this, [this] {
            if (!refreshBlocked && state.name.isEmpty()) changeName(true);
        });
    }

protected:
    bool eventFilter(QObject* object, QEvent* event) override {
        if (object == game && overlay && event->type() == QEvent::Resize)
            overlay->setGeometry(game->rect());
        return QWidget::eventFilter(object, event);
    }

private:
    State state;
    bool bot = false, fullBot = false, playing = false, waitingBot = false, refreshBlocked = false;
    int botTicket = 0;
    QStackedWidget* pages = nullptr;
    QWidget *menu = nullptr, *game = nullptr;
    Board* board = nullptr;
    QLabel *stone = nullptr, *greeting = nullptr, *hint = nullptr, *status = nullptr,
           *redCard = nullptr, *whiteCard = nullptr, *clock = nullptr, *score = nullptr;
    QPushButton* resume = nullptr;
    ResultShade* overlay = nullptr;
    ResultMedallion* medallion = nullptr;
    QWidget* resultCard = nullptr;
    QLabel *resultTitle = nullptr, *resultReason = nullptr;
    QListWidget* history = nullptr;

    static QLabel* line(const QString& value, const QString& style = {}) {
        auto* label = new QLabel(value);
        label->setTextFormat(Qt::PlainText);
        label->setObjectName(style);
        return label;
    }
    QPushButton* button(const QString& name, QLayout* layout, std::function<void()> action) {
        auto* result = new QPushButton(name);
        layout->addWidget(result);
        connect(result, &QPushButton::clicked, this, std::move(action));
        return result;
    }
    QString mode() const { return bot ? "bot" : "match"; }
    QString player(char side) const {
        return side == 'r' ? (state.name.isEmpty() ? "Red" : state.name) :
               bot ? "Bot" : (state.guest.isEmpty() ? "White" : state.guest);
    }
    bool request(const QStringList& args, const QByteArray& in = {}, bool alert = true) {
        QByteArray answer;
        QString error;
        if (!callBackend(args, in, answer, error)) {
            refreshBlocked = true;
            if (alert) QMessageBox::warning(this, "Checkers", error);
            else if (playing) status->setText(error);
            else hint->setText(error);
            return false;
        }
        refreshBlocked = false;
        state = readState(answer);
        return true;
    }
    bool refresh(const QString& target, bool alert = true) {
        return request({"state", target}, {}, alert);
    }

    void makeMenu() {
        menu = new QWidget;
        auto* row = new QHBoxLayout(menu);
        row->addStretch();
        auto* col = new QVBoxLayout;
        col->setSpacing(12);
        row->addLayout(col, 3);
        row->addStretch();
        col->addStretch();
        stone = line("", "stone");
        stone->setFixedSize(150, 150);
        stone->setAlignment(Qt::AlignCenter);
        // Bacman ekranin dnum enq mer taxtacic sarqac logo-n.
        const QPixmap mark(":/ui/assets/checkers-logo.png");
        if (!mark.isNull()) {
            const qreal scale = devicePixelRatioF();
            auto badge = mark.scaled(QSize(150, 150) * scale, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            badge.setDevicePixelRatio(scale);
            stone->setPixmap(badge);
            stone->setAccessibleName("C++ Checkers");
        } else {
            stone->setText("C++");
        }
        col->addWidget(stone, 0, Qt::AlignCenter);
        greeting = line("Welcome!", "title");
        greeting->setAlignment(Qt::AlignCenter);
        col->addWidget(greeting);
        auto* name = button("Change Name", col, [this] { changeName(false); });
        name->setObjectName("changeName");
        button("Play vs Bot", col, [this] { startBot(true); })->setObjectName("primary");
        button("Play with a Friend", col, [this] { startMatch(); });
        resume = button("Continue Game", col, [this] {
            if (ensureName() && refresh("match") && state.saved) openGame(false);
        });
        hint = line("");
        col->addWidget(hint);
        button("Beat the Bot (Challenge)", col, [this] { startBot(false); });
        auto* files = new QHBoxLayout;
        button("Export Save", files, [this] { exportSave(); });
        button("Import Save", files, [this] { importSave(); });
        col->addLayout(files);
        col->addStretch();
        pages->addWidget(menu);
    }

    void makeGame() {
        game = new QWidget;
        auto* outer = new QVBoxLayout(game);
        outer->setContentsMargins(25, 16, 26, 22);
        status = line("", "title");
        status->setWordWrap(true);
        outer->addWidget(status);
        auto* row = new QHBoxLayout;
        board = new Board;
        board->selectedSquare = [this](int square) { clickSquare(square); };
        row->addWidget(board, 1);
        auto* aside = new QVBoxLayout;
        auto* panel = new QWidget;
        panel->setFixedWidth(253);
        panel->setLayout(aside);
        redCard = line("", "card"); whiteCard = line("", "card");
        clock = line("", "clock"); score = line("", "card");
        aside->addWidget(redCard);
        aside->addWidget(whiteCard);
        aside->addWidget(clock);
        aside->addWidget(score);
        aside->addWidget(line("MOVE HISTORY", "caption"));
        history = new QListWidget;
        aside->addWidget(history, 1);
        auto* options = new QHBoxLayout;
        button("Rules", options, [this] { showRules(); });
        button("Back to Menu", options, [this] { showMenu(); });
        aside->addLayout(options);
        row->addWidget(panel);
        outer->addLayout(row, 1);
        pages->addWidget(game);
        makeResult();
    }

    // Xaxi ardyunqy cuyc enq talis arandzin patuhanikic.
    void makeResult() {
        overlay = new ResultShade(game);
        overlay->setObjectName("resultShade");
        overlay->setStyleSheet("QWidget#resultShade { background: transparent; border: none; }");
        overlay->setAutoFillBackground(false);
        auto* center = new QHBoxLayout(overlay);
        resultCard = new QWidget;
        resultCard->setObjectName("resultCard");
        resultCard->setFixedWidth(405);
        center->addWidget(resultCard, 0, Qt::AlignCenter);
        auto* col = new QVBoxLayout(resultCard);
        col->setContentsMargins(25, 14, 25, 23);
        col->setSpacing(10);
        medallion = new ResultMedallion(resultCard);
        col->addWidget(medallion, 0, Qt::AlignHCenter);
        resultTitle = line("", "resultTitle");
        resultTitle->setAlignment(Qt::AlignCenter);
        resultTitle->setWordWrap(true);
        col->addWidget(resultTitle);
        resultReason = line("", "resultReason");
        resultReason->setAlignment(Qt::AlignCenter);
        resultReason->setWordWrap(true);
        col->addWidget(resultReason);
        col->addSpacing(7);
        auto* actions = new QHBoxLayout;
        auto* replay = button("Play Again", actions, [this] {
            if (bot) startBot(fullBot); else startMatch();
        });
        replay->setObjectName("replay");
        button("Main Menu", actions, [this] { showMenu(); });
        col->addLayout(actions);
        overlay->hide();
        game->installEventFilter(this);
    }

    void showResult() {
        const char loser = state.winner == 'r' ? 'w' : 'r';
        const bool opponentWon = bot && state.winner == 'w';
        const QString accent = opponentWon ? "#c98c72" : "#e9bc7f";
        medallion->bright = !opponentWon;
        medallion->update();
        resultTitle->setText(bot ? (opponentWon ? "Bot Wins" : "You Win!")
                                 : player(state.winner) + " Wins!");
        if (state.reason == "timeout")
            resultReason->setText(bot ? "Time's up." : player(loser) + " ran out of time.");
        else if (bot)
            resultReason->setText(opponentWon ? "You have no legal moves left." : "The bot has no moves left.");
        else resultReason->setText(player(loser) + " has no legal moves left.");
        resultCard->setStyleSheet(QString(R"(
            QWidget#resultCard { background:#2d2021; border:2px solid %1; border-radius:16px; }
            QLabel#resultTitle { background:transparent; color:#fae6c4; font-size:31px; font-weight:bold; }
            QLabel#resultReason { background:transparent; color:#dbc3a9; }
            QPushButton { background:#392729; color:#fae6c4; border:1px solid %1; }
            QPushButton:hover { background:#523638; }
            QPushButton#replay { background:%1; color:#271c17; font-weight:bold; }
            QPushButton#replay:hover { background:#f4d7ae; }
        )").arg(accent));
        medallion->setStyleSheet("background:transparent;");
        overlay->setGeometry(game->rect());
        overlay->raise();
        overlay->show();
    }

    bool changeName(bool first) {
        bool ok = false;
        const QString entered = QInputDialog::getText(this, "Player Name",
            first ? "Enter your player name:" : "Change your player name:",
            QLineEdit::Normal, state.name, &ok).trimmed();
        if (!ok || entered.isEmpty()) return false;
        if (!request({"name"}, entered.toUtf8() + '\n')) return false;
        showMenu();
        return true;
    }

    bool ensureName() { return !state.name.isEmpty() || changeName(true); }

    void showMenu() {
        overlay->hide();
        playing = false;
        waitingBot = false;
        ++botTicket;
        pages->setCurrentWidget(menu);
        const bool loaded = refresh("match", false);
        greeting->setText(state.name.isEmpty() ? "Welcome!" : "Welcome, " + state.name + "!");
        resume->setEnabled(loaded && state.saved);
        if (loaded) hint->setText(!state.saved ? "No saved game yet" :
                      state.active ? "Your previous game is ready" : "View the last game's result");
    }

    void startMatch() {
        if (!ensureName() || !refresh("match")) return;
        if (state.active && QMessageBox::question(this, "New Game",
            "Replace the saved game and start a new match?") != QMessageBox::Yes) return;
        bool ok = false;
        const QString guest = QInputDialog::getText(this, "Play with a Friend",
            "Second player name (optional):", QLineEdit::Normal, "", &ok).trimmed();
        if (ok && request({"new"}, guest.toUtf8() + '\n')) openGame(false);
    }

    void startBot(bool full) {
        if (ensureName() && request({full ? "bot-full" : "bot-new"})) {
            fullBot = full;
            openGame(true);
        }
    }

    void openGame(bool againstBot) {
        bot = againstBot;
        playing = true;
        waitingBot = false;
        ++botTicket;
        board->selected = -1;
        pages->setCurrentWidget(game);
        board->clearCrownEffect();
        draw();
        queueBot();
    }

    void draw() {
        if (state.board.size() != 64) return;
        board->pieces = state.board;
        board->moves = state.moves;
        if (state.forced >= 0) board->selected = state.forced;
        board->update();
        const int red = state.board.count('r') + state.board.count('R');
        const int white = state.board.count('w') + state.board.count('W');
        const QString redMark = state.turn == 'r' && state.winner == '.' ? "TURN | " : "";
        const QString whiteMark = state.turn == 'w' && state.winner == '.' ? "TURN | " : "";
        redCard->setText(redMark + player('r') + "  /  " + QString::number(red) + (red == 1 ? " piece" : " pieces"));
        whiteCard->setText(whiteMark + player('w') + "  /  " + QString::number(white) + (white == 1 ? " piece" : " pieces"));
        redCard->setStyleSheet(redMark.isEmpty() ? "" : "border:2px solid #e7bd81;");
        whiteCard->setStyleSheet(whiteMark.isEmpty() ? "" : "border:2px solid #e7bd81;");
        score->setText(bot ? (fullBot ? "Full game vs Bot | Unranked" : "Practice challenge | Unranked") :
            QString("Match Score   %1 : %2").arg(state.redWins).arg(state.whiteWins));
        const bool gameOver = state.winner != '.';
        if (gameOver) {
            const QString reason = state.reason == "timeout" ? "Time's Up" : "No Legal Moves";
            status->setText("Game Over | " + player(state.winner) + " wins | " + reason);
        } else if (state.forced >= 0) status->setText("Continue with the same piece");
        else if (!state.moves.empty() && state.moves.front().captured >= 0)
            status->setText(player(state.turn) + " | Capture required");
        else status->setText(bot && state.turn == 'w' ? "Bot is choosing a move" : player(state.turn) + "'s turn");
        history->clear();
        for (const auto& m : state.history) {
            const QString arrow = m.captured < 0 ? "  >  " : "  x  ";
            history->addItem(labelForSquare(m.from) + arrow + labelForSquare(m.to));
        }
        history->scrollToBottom();
        updateClock();
        if (gameOver) showResult();
        else overlay->hide();
    }

    void showNewKing(const QByteArray& before, int square) {
        if (square < 0 || square >= state.board.size()) return;
        const char piece = state.board[square];
        if ((piece == 'R' || piece == 'W') && state.board.count(piece) > before.count(piece))
            board->crownEffect(square);
    }

    // Patuhany cuyc e talis mijuki tvac qaylery, isk kanonnery chi voroshum.
    void clickSquare(int square) {
        if (!playing || state.winner != '.' || waitingBot || (bot && state.turn == 'w')) return;
        for (const auto& m : state.moves) {
            if (m.from != board->selected || m.to != square) continue;
            const BoardMove move = m;
            const auto before = state.board;
            if (request({"move", mode(), labelForSquare(move.from), labelForSquare(move.to)}, {}, false)) {
                board->selected = -1;
                draw();
                board->captureEffect(move.captured);
                showNewKing(before, move.to);
                queueBot();
            } else if (refresh(mode(), false)) draw();
            return;
        }
        const bool playable = std::any_of(state.moves.begin(), state.moves.end(),
            [square](const BoardMove& m) { return m.from == square; });
        if (state.forced < 0) board->selected = playable ? square : -1;
        board->update();
    }

    void queueBot() {
        if (!playing || !bot || state.turn != 'w' || state.winner != '.') return;
        waitingBot = true;
        const int ticket = ++botTicket;
        QTimer::singleShot(380, this, [this, ticket] {
            if (ticket != botTicket || !playing || !bot) return;
            const auto oldHistory = state.history;
            const auto before = state.board;
            if (request({"bot-step"}, {}, false)) {
                draw();
                if (!state.history.empty() && (state.history.size() != oldHistory.size() ||
                    oldHistory.empty() || state.history.back().to != oldHistory.back().to))
                    board->captureEffect(state.history.back().captured);
                if (!state.history.empty()) showNewKing(before, state.history.back().to);
            }
            waitingBot = false;
        });
    }

    // Cuyc enq talis, te qani varkyan e mnacel minchev verjnazhamkety.
    void updateClock() {
        if (bot || state.deadline <= 0 || state.winner != '.') {
            clock->setText(bot ? "Untimed" : "");
            return;
        }
        const qint64 remaining = std::max<qint64>(0, state.deadline - QDateTime::currentSecsSinceEpoch());
        clock->setText(QString("%1:%2").arg(remaining / 60).arg(remaining % 60, 2, 10, QChar('0')));
        clock->setStyleSheet(remaining <= 10 ? "color:#f0a64a;" : "color:#f4deb5;");
    }

    void tick() {
        if (!playing || bot || refreshBlocked || state.deadline <= 0 || state.winner != '.') return;
        updateClock();
        if (QDateTime::currentSecsSinceEpoch() >= state.deadline && refresh("match", false)) draw();
    }

    // Mijukic stanum enq pahvac tvyalnery ev grum yntrac faylum.
    void exportSave() {
        const QString file = QFileDialog::getSaveFileName(this, "Export Save", "checkers-save.txt", "Text files (*.txt)");
        if (file.isEmpty()) return;
        QString error;
        QByteArray bytes;
        if (!callBackend({"export"}, {}, bytes, error)) {
            QMessageBox::warning(this, "Export Save", error);
            return;
        }
        QSaveFile out(file);
        if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() || !out.commit())
            QMessageBox::warning(this, "Export Save", "Could not write the selected file.");
        else hint->setText("Save exported.");
    }

    void importSave() {
        const QString path = QFileDialog::getOpenFileName(this, "Import Save", {}, "Text files (*.txt)");
        if (path.isEmpty() || QMessageBox::question(this, "Import Save",
            "Replace the current player names, score, and saved game?") != QMessageBox::Yes) return;
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly) || file.size() > 20000) {
            QMessageBox::warning(this, "Import Save", "Cannot open this save file.");
            return;
        }
        if (request({"import"}, file.readAll())) showMenu();
    }

    void showRules() {
        QMessageBox::information(this, "Rules",
            "Move diagonally on dark squares. A regular piece moves one square forward, "
            "but it can capture forward or backward. A king can move along any clear diagonal and "
            "capture one opponent per jump, landing on an empty square beyond it. If you can capture, you must. "
            "Keep jumping with the same piece when required; reaching the far row crowns it and ends its turn. "
            "A player with no legal move loses. Local turns have a 60-second deadline that continues outside the game.");
    }
};

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName("Coursework");
    QApplication::setApplicationName("CppCheckers");
    Window window;
    window.show();
    return app.exec();
}
