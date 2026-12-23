#pragma once
#include "board.h"
#include <QStringList>

struct State {
    QString name, guest = "White", reason;
    int redWins = 0, whiteWins = 0, forced = -1;
    bool saved = false, active = false;
    char turn = 'r', winner = '.';
    qint64 deadline = 0;
    QByteArray board;
    std::vector<BoardMove> moves, history;
};

bool callBackend(const QStringList& arguments, const QByteArray& input, QByteArray& output, QString& error);
State readState(const QByteArray& reply);
QString labelForSquare(int i);
