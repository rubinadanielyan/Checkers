#pragma once
#include <QWidget>
#include <functional>
#include <vector>

struct BoardMove {
    int from = -1, to = -1, captured = -1;
};

// Taqhtaky nkarel ev sexmvac vandaky poxancel patuhanin.
class Board : public QWidget {
public:
    explicit Board(QWidget* parent = nullptr);
    QByteArray pieces = QByteArray(64, '.');
    std::vector<BoardMove> moves;
    std::function<void(int)> selectedSquare;
    int selected = -1;
    void captureEffect(int square);
    void crownEffect(int square);
    void clearCrownEffect();

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;

private:
    QRectF grid() const;
    int spark = -1;
    int sparkId = 0;
    int crowned = -1, crownId = 0;
    double crownProgress = 0;
};
