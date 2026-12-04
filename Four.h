//*********************************************************************************************
//* Programme : Four.h                                             Date : 13/11/2026
//*--------------------------------------------------------------------------------------------
//* Dernière mise à jour : 27/11/2026
//*Classe : CIEL2
//* Programmeurs : Thibaud Chenaver                             
//*                Jules Longa
//*--------------------------------------------------------------------------------------------
//* But : Déclaration des fonction et variable de la classe Four
//* Programmes associés : Adlink et Qt
//*********************************************************************************************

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
#ifndef NOMINMAX //vérifie si NOMIMAX est présent lors de la compilation
#define NOMINMAX //empeche windows.h de crée ces propres macro min et max
#endif
#include "Dask64.h"
#undef NoError

class Four : public QMainWindow
{
    Q_OBJECT

public:
    Four(QWidget *parent = nullptr);

    void InitializeCard();   // initialisation de la carte PCI-9111DG et la configure
    void ReadTension();     // Lit la tension brute sur la voie 0
    void ReadTemperature();// Lit la tension, la convertit en °C et régule
    void UpdateGraph(double temperature);

    ~Four();  //destructeur

private:
    Ui::fourClass ui;

    I16 cardId; // Identifiant renvoyé par Register_Card

    bool isHeating;    // true si le chauffage est en marche
    double temp;      // Température valeur initiale
    double consigne; // Température cible en °C
    int puissance;  // Puissance de chauffe en % (0 à 100)
    int intervalleEchantillon; // Période entre deux mesures (en millisecondes)

    QTimer* sampleTimer;

    QGraphicsScene* graphScene;
    std::vector<QPointF> dataPoints;
    double timeElapsed; // Temps écoulé depuis la 1re mesure, en secondes

public slots:

    void OnFourButtonClicked(); // Bouton "Chauffer / Arret"

    void startHeat(); // Applique la tension de commande et démarre le timer
    void stopHeat(); // Met la sortie à 0 V et arrête le timer

    void SetPower(int value);    // Slider de puissance (en %)
    void SetConsigne(int value);// Slider de consigne (en °C)

    void UpdateStatutChauffage();// Appelé par le timer : mesure et régulation

};

