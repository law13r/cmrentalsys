#pragma once
#include <QWidget>

// Сигнальная жёлто-графитовая полоса, как на кромке отвала или противовесе крана
class HazardStripe : public QWidget {
protected:
    void paintEvent(QPaintEvent* event) override;

public:
    explicit HazardStripe(QWidget* parent = nullptr);
};
