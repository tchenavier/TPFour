//*********************************************************************************************
//* Programme : Four.cpp                                             Date : 13/11/2026
//*--------------------------------------------------------------------------------------------
//* Dernière mise à jour : 27/11/2026
//*Classe : CIEL2
//* Programmeurs : Thibaud Chenaver                             
//*                Jules Longa
//*--------------------------------------------------------------------------------------------
//* But : Fais fonctionner le four, mise en route, arret et réglage ainsi que les sécuriter de se dernier.
//* Programmes associés : Adlink et Qt
//*********************************************************************************************

#include "Four.h"
#include <QTimer>
#include <QUrlQuery>
#include "Dask.h"


//---------------------------------------------------------------------------------------------
//*  Constructeur de l'objet
//---------------------------------------------------------------------------------------------
Four::Four(QWidget* parent)
    : QMainWindow(parent), cardId(-1), timeElapsed(0.0)
{
    isHeating = false;// Le four est éteint au démarrage
    temp = 20;       // Température de départ
    consigne = 20;  // Consigne de départ : 20 °C
    puissance = 0; // Puissance de départ : 0 %
    intervalleEchantillon = 10000; // Mesure toutes les 10 000 ms = 10 s

    ui.setupUi(this);

    // Connexions interface -> slots
    connect(ui.pushButton, &QPushButton::clicked, this, &Four::OnFourButtonClicked);
    connect(ui.powerSlider, &QSlider::valueChanged, this, &Four::SetPower);
    connect(ui.consigneSlider, &QSlider::valueChanged, this, &Four::SetConsigne);

    graphScene = new QGraphicsScene(this);
    ui.temperatureGraphView->setScene(graphScene);

    graphScene->setSceneRect(0, 0, 600, 300);
    ui.temperatureGraphView->setRenderHint(QPainter::Antialiasing);
    // Le timer est créé ici mais n'ai pas démarré
    sampleTimer = new QTimer(this);
    connect(sampleTimer, &QTimer::timeout, this, &Four::UpdateStatutChauffage);

    InitializeCard();
}

//---------------------------------------------------------------------------------------------
//*  initialisation de la carte
//---------------------------------------------------------------------------------------------
void Four::InitializeCard()
{
    // Register_Card : initialise la carte PCI-9111DG (n° 0)  
   // et renvoie un identifiant (>= 0 si OK, code d'erreur négatif sinon).
    cardId = Register_Card(PCI_9111DG, 0);
    if (cardId >= 0) {
        ui.cardLogBox->addItem("Ouverture carte OK");
        AI_9111_Config(cardId, TRIG_INT_PACER, P9111_TRGMOD_SOFT, 0); // Configure l'acquisition analogique
        ReadTension(); // Première lecture pour vérifier que la carte répond
    }
    else {
        ui.cardLogBox->addItem("Erreur d'ouverture de la carte");
    }
}

//---------------------------------------------------------------------------------------------
//*  Lecture de la tension brut pour le journal
//---------------------------------------------------------------------------------------------
void Four::ReadTension()
{
    if (cardId >= 0) {  // On ne lit que si la carte répond
        double tension;// Reçoit la valeur lue, en volts
         // AI_VReadChannel : conversion A/N logicielle sur la voie 0,
        // plage +/-10 V (AD_B_10_V). Renvoie < 0 en cas d'erreur
        if (AI_VReadChannel(cardId, 0, AD_B_10_V, &tension) < 0) {
            ui.cardLogBox->addItem("Erreur de tension");
        }
        else {
            ui.cardLogBox->addItem("Tension: " + QString::number(tension));
        }
    }
}

//---------------------------------------------------------------------------------------------
//*  Lecture de la température
//---------------------------------------------------------------------------------------------
void Four::ReadTemperature()
{
    if (cardId >= 0) {
        double tension;
        if (AI_VReadChannel(cardId, 0, AD_B_10_V, &tension) < 0) { //Lecture de la tension du capteur sur la voie 0
            ui.cardLogBox->addItem("Erreur de temperature");
            puissance = 10;
        }
        else {
            double temperature = 43.76 * tension - 58.29; // Conversion tension -> température  T(°C) = 43.76 * U(V) - 58.29
            // Affichage dans l'interface
            ui.tempStatLabel->setText(QString("Temperature actuelle: %1 °C").arg(temperature));
            ui.graphicBox->addItem("Temperature: " + QString::number(temperature) + " .C");
            ui.graphicBox->scrollToBottom(); // Fait défiler la liste jusqu'au dernier ajout

            //Régulation pas à pas, on corrige la puissance progression de 10 % à chaque fois
            if (temperature < consigne) {
                puissance += 10;
                if (puissance > 100) puissance = 100;
                ui.cardLogBox->addItem("Chauffage actif : augmentation de la puissance.");
                startHeat(); // Renvoie la nouvelle tension à la carte
            }
            else if (temperature > consigne) {
                puissance -= 10; // Si la chaleur est trop élever, la puissance diminue (jamais en dessous de 10 %)
                if (puissance < 10) puissance = 10;
                ui.cardLogBox->addItem("La temperature est trop elevee : reduction de la puissance.");
                startHeat();
            }

            ui.tempStatLabel->setText(QString("Temperature actuelle : %1.C").arg(temperature));

            // mise à jour du graphe
            UpdateGraph(temperature);
        }
    }
}

//---------------------------------------------------------------------------------------------
//*  Bouton marche arret
//---------------------------------------------------------------------------------------------
void Four::OnFourButtonClicked()
{
    if (!isHeating)
    {
        startHeat(); // Four éteint -> le four démarre
    }
    else
    {
        stopHeat(); // Four allumé -> le four s'arrête
    }
}

//---------------------------------------------------------------------------------------------
//*  démarage et mise ajour du chauffage
//---------------------------------------------------------------------------------------------
void Four::startHeat()
{
    if (cardId < 0) { // impossible de chauffer si la carte n'est pas initialisée
        ui.cardLogBox->addItem("Erreur la carte n'es pas initialisee.");
        return;
    }

    // Conversion puissance (0-100 %) -> tension de sortie (0-10 V)
   // Exemple : 50 % -> 5.0 V
    double tension = (puissance / 100.0) * 10.0;

    // AO_VWriteChannel : écrit la tension sur la sortie analogique de la voie 0.
   // Renvoie une valeur négative en cas d'erreur.
    if (AO_VWriteChannel(cardId, 0, tension) < 0) {
        ui.cardLogBox->addItem("Erreur de demarrage de la chauffage.");
    }
    else {
        ui.cardLogBox->addItem("Chauffage demarre a " + QString::number(tension) + "V");
        isHeating = true;
        sampleTimer->start(intervalleEchantillon); // Relance le timer : tick toutes les 10 s
        ui.pushButton->setText("Arret");          // Le bouton devient "Arret"
    }
}

//---------------------------------------------------------------------------------------------
//*  arret du chaufage
//---------------------------------------------------------------------------------------------
void Four::stopHeat()
{
    if (cardId < 0) {
        ui.cardLogBox->addItem("Erreur carte non initialisee");
        return;
    }

    // On met la sortie à 0 V il n'y a plus de chauffe
    if (AO_VWriteChannel(cardId, 0, 0.0) < 0) {
        ui.cardLogBox->addItem("Erreur arret de chauffage");
    }
    else {
        ui.cardLogBox->addItem("Chauffage arrete");
        isHeating = false;
        sampleTimer->stop();                 // Plus de mesures périodiques
        ui.pushButton->setText("Chauffer"); // Le bouton redevient "Chauffer"
    }
}

//---------------------------------------------------------------------------------------------
//*  slider de puissance
//* Paramètres :
//* int value de la puissance
//---------------------------------------------------------------------------------------------
void Four::SetPower(int value)
{
    puissance = value; // Nouvelle puissance en %
    ui.powerValue->setText(QString("%1%").arg(puissance)); // Mise à jour des textes affichés
    ui.powerStatLabel->setText(QString("Puissance: %1%").arg(puissance));

    // Si le four chauffe déjà, on applique tout de suite la nouvelle puissance
    if (isHeating) {
        startHeat();
    }
}

//---------------------------------------------------------------------------------------------
//* slider de consigne
//* Paramètres :
//* int value pour la température
//---------------------------------------------------------------------------------------------
void Four::SetConsigne(int value)
{
    consigne = (double)value; // Nouvelle température cible en °C

    if (consigne > 65.0) { // la consigne ne doit pas dépasser 65 °C
        consigne = 65.0;
        ui.cardLogBox->addItem("Consigne limitee a 65 °C !");
    }
    ui.consigneValue->setText(QString("%1.C").arg(consigne));
    ui.consigneStatLabel->setText(QString("Consigne: %1.C").arg(consigne));
}

//---------------------------------------------------------------------------------------------
//* Slot appeler par le timer (toutes les 10 s quand le four chauffe)
//---------------------------------------------------------------------------------------------
void Four::UpdateStatutChauffage()
{
    ReadTemperature(); // Mesure et régulation
    ReadTension();    // Ajoute la tension brute dans le journal
}

//---------------------------------------------------------------------------------------------
//* Tracé du graphique
//* Paramètres :
//* double temperature de la puissance pour le graphique
//---------------------------------------------------------------------------------------------
void Four::UpdateGraph(double temperature)
{

    // Ajoute le nouveau point : x = temps écoulé (s), y = température (°C)
    dataPoints.emplace_back(timeElapsed, temperature);

    graphScene->clear(); // Efface tout le dessin précédent

    const int margin = 50; // Marge pour les graduations
    const int graphWidth = 600 + margin;
    const int graphHeight = 300 + margin;

    // Axe horizontal (temps)
    graphScene->addLine(margin, graphHeight - margin, graphWidth, graphHeight - margin, QPen(Qt::black, 2));

    // Axe vertical (température)
    graphScene->addLine(margin, graphHeight - margin, margin, 0, QPen(Qt::black, 2));

    // Graduations de l'axe X : 0 à 10 minutes, une toutes les 60 px
    for (int i = 0; i <= 10; ++i) {
        int x = margin + i * 60;
        graphScene->addLine(x, graphHeight - margin, x, graphHeight - margin - 5, QPen(Qt::black));
        graphScene->addText(QString("%1").arg(i))->setPos(x - 10, graphHeight - margin + 5);
    }

    // Graduations de l'axe Y : de 10 à 80 °C, une tous les 5 °C (20 px)
    for (int i = 0; i <= 14; ++i) {
        int y = graphHeight - margin - i * 20;
        graphScene->addLine(margin, y, margin + 5, y, QPen(Qt::black));
        graphScene->addText(QString("%1").arg(10 + i * 5))->setPos(margin - 35, y - 10);
    }

    graphScene->addText("Temps en minutes")->setPos((graphWidth - margin) / 2, graphHeight - margin + 20);
    QGraphicsTextItem* yAxisLabel = graphScene->addText("Temperature en degre Celsius");
    yAxisLabel->setRotation(-90);
    yAxisLabel->setPos(margin - 50, (graphHeight - margin) / 2 + 20);

    QPointF lastPoint(margin, graphHeight - margin - dataPoints[0].y() * 3);
    for (size_t i = 0; i < dataPoints.size(); ++i) {
        QPointF currentPoint(margin + (dataPoints[i].x() / 60.0) * 60, graphHeight - margin - dataPoints[i].y() * 3);

        if (i > 0) {
            graphScene->addLine(QLineF(lastPoint, currentPoint), QPen(Qt::blue, 2));
        }

        graphScene->addEllipse(currentPoint.x() - 3, currentPoint.y() - 3, 6, 6, QPen(Qt::red), QBrush(Qt::red));
        lastPoint = currentPoint;
    }

    timeElapsed += intervalleEchantillon / 1000.0;
}

//---------------------------------------------------------------------------------------------
//* Le destructeur et arret du four
//---------------------------------------------------------------------------------------------
Four::~Four() //arréte du four
{
    // Arrête le chauffage si nécessaire pour éviter tout problème lors de la fermeture de l'application
    if (isHeating) {
        stopHeat();
    }

    // Stoppe le timer pour éviter d'essayer de déclencher une opération après la fermeture
    if (sampleTimer) {
        sampleTimer->stop();
    }

    // Libère la mémoire allouée pour la scène graphique
    if (graphScene) {
        delete graphScene;
    }

    // Supprime le timer (bien que sampleTimer soit déjà supprimé dans le parent, c'est une bonne pratique)
    delete sampleTimer;

    Release_Card(0); //libérer la carte en fin de programme
}
