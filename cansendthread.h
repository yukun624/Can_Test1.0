#ifndef CANSENDTHREAD_H
#define CANSENDTHREAD_H

#include <QObject>
#include <QThread>
#include "ControlCAN.h"
#include <QDebug>
#include <QMutexLocker>
#include <QMutex>
#include <QVector>
#include <QEventLoop>
#include <QMessageBox>
#include <QTime>
#include <QCoreApplication>

class CANSendThread : public QObject
{
    Q_OBJECT
public:
    explicit CANSendThread(QObject *parent = nullptr);

    void sendData(int ID,int FramType,QByteArray &ch);

    void delayms(int msec);

    void stop();

signals:
    signal_sendconunts_to_display(long sendcount);
    signal_sendErrorWarning();

public slots:
    slot_sendDataCycle(QVector<bool> Array_MsgSendIndex,
                       QVector<QString> Array_FramType,
                       QVector<int> Array_MsgSendId,
                       QVector<QByteArray> Array_MsgSendData,
                       QVector<int> Array_FrameInr,long SendNumTimes,
                       QVector<long> Array_FrameDelayTime);
    slot_get_stopSendDataStatus(bool stop_senddataStatus);
    slot_get_pauseSendDataStatus(bool pause_senddataStatus);
    slot_get_canDevicePara(int deviceType_Val,int debicIndex_Val,int debicCom_Val);

public:
    int deviceType;
    int debicIndex;
    int baundRate;
    int debicCom;
    long sendcount;
    int FramType_int;
    bool stop_senddata, pause_senddata;
    int MsgIndex;
    long CurCnt;
    long CurFramClyles;

};

#endif // CANSENDTHREAD_H
