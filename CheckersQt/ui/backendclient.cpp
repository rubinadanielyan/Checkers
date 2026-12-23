#include "backendclient.h"
#include <QCoreApplication>
#include <QDir>
#include <QProcess>
#include <QStandardPaths>

static int squareIndex(const QByteArray& text) {
    if (text.size() != 2 || text[0] < 'a' || text[0] > 'h' ||
        text[1] < '1' || text[1] > '8') return -1;
    return (text[1]-'1')*8 + text[0]-'a';
}

QString labelForSquare(int i) {
    if (i < 0 || i > 63) return "-";
    return QString(QChar('a' + i%8)) + QChar('1' + i/8);
}

bool callBackend(const QStringList& arguments, const QByteArray& input, QByteArray& output, QString& error) {
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (folder.isEmpty() || !QDir().mkpath(folder)) {
        error = "Cannot open the local save folder.";
        return false;
    }
    QString executable = QCoreApplication::applicationDirPath() + "/checkers_backend";
#ifdef Q_OS_WIN
    executable += ".exe";
#endif
    // Patuhany xaxi mijuky bacum e vorpes arandzin tsragir.
    QProcess process;
    process.setWorkingDirectory(folder);
    process.start(executable, arguments);
    if (!process.waitForStarted(2000)) {
        error = "Cannot start the C++ backend. " + process.errorString();
        return false;
    }
    if (!input.isEmpty()) process.write(input);
    process.closeWriteChannel();
    if (!process.waitForFinished(2500)) {
        process.kill();
        process.waitForFinished();
        error = "The C++ backend did not respond.";
        return false;
    }
    output = process.readAllStandardOutput();
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        error = QString::fromUtf8(process.readAllStandardError()).trimmed();
        if (error.isEmpty()) error = "The C++ backend stopped unexpectedly.";
        return false;
    }
    return true;
}

State readState(const QByteArray& reply) {
    State state;
    for (QByteArray line : reply.split('\n')) {
        if (line.endsWith('\r')) line.chop(1);
        const auto space = line.indexOf(' ');
        if (space < 0) continue;
        const auto key = line.left(space), val = line.mid(space + 1);
        if (key == "NAME") state.name = QString::fromUtf8(val);
        else if (key == "GUEST") state.guest = QString::fromUtf8(val);
        else if (key == "SCORE") {
            const auto fields = val.split(' ');
            if (fields.size() == 2) {
                state.redWins = fields[0].toInt();
                state.whiteWins = fields[1].toInt();
            }
        } else if (key == "SAVED") state.saved = val == "1";
        else if (key == "ACTIVE") state.active = val == "1";
        else if (key == "BOARD" && val.size() == 64) state.board = val;
        else if (key == "TURN" && val.size() == 1) state.turn = val[0];
        else if (key == "WINNER" && val.size() == 1) state.winner = val[0];
        else if (key == "REASON") state.reason = QString::fromUtf8(val);
        else if (key == "DEADLINE") state.deadline = val.toLongLong();
        else if (key == "FORCED") state.forced = squareIndex(val);
        else if (key == "MOVE" || key == "HISTORY") {
            const auto fields = val.split(' ');
            if (fields.size() != 3) continue;
            BoardMove m{squareIndex(fields[0]), squareIndex(fields[1]), squareIndex(fields[2])};
            if (key == "MOVE") state.moves.push_back(m);
            else state.history.push_back(m);
        }
    }
    return state;
}
