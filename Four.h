#pragma once
#include <QtWidgets/QMainWindow>
#include <QTimer>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QPainter>
#include <vector>
#include "ui_Four.h"

// Dask64.h doit etre inclus APRES Qt : il definit une macro NoError
// qui casse les en-tetes Qt (qstringconverter_base.h).
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Dask64.h"
#undef NoError

class Four : public QMainWindow
{
    Q_OBJECT

public:
    Four(QWidget *parent = nullptr);

    void InitializeCard();
    void ReadTension();
    void ReadTemperature();
    void UpdateGraph(double temperature);

    ~Four();

private:
    Ui::fourClass ui;

    I16 cardId;

    bool isHeating;
    double temp;
    double consigne;
    int puissance;
    int intervalleEchantillon;

    QTimer* sampleTimer;

    QGraphicsScene* graphScene;
    std::vector<QPointF> dataPoints;
    double timeElapsed;

public slots:

    void OnFourButtonClicked();

    void startHeat();
    void stopHeat();

    void SetPower(int value);
    void SetConsigne(int value);

    void UpdateStatutChauffage();
};

