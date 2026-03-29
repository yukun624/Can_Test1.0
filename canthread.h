#ifndef CANTHREAD_H
#define CANTHREAD_H

#include <QThread>
#include "ControlCAN.h"
#include <QDebug>
#include <QMutexLocker>
#include <QMutex>

class CANThread:public QObject
{
    Q_OBJECT
public:
    CANThread();

    void stop();

    bool openCAN();

    void closeCAN();

    void ByteArrayReverse(uint8_t *pByteArr,uint16_t nByteCount);

    int deviceType;
    int debicIndex;
    int baundRate;
    int debicCom;
    bool stopped;

    QString falg_lampmode;

    union
    {
       float data_f;
       uint32_t data_u32;
       uint8_t data_ByteArray[4];
    }DataFormatConver;

signals:
    void getProtocolData(VCI_CAN_OBJ *vci,DWORD dwRel);
    void getAccData(double AccX,double AccY,double AccZ);
    void signal_display_data(QString str_data);
    void signal_getActTime(unsigned int Tx, unsigned int Ty, unsigned int Tz);
    void signal_getOrgVolData(QByteArray OrgVolbuf);
    void signal_getOrgLuxData(QByteArray OrgLuxbuf);
    void signal_getNewLuxData(QByteArray NewLuxbuf, int ID, bool isRateornot);

public slots:
    void stopgetData();
    void slot_can_receive_processing();

private:
    void sleep(unsigned int msec);
    QMutex mutex;

};

#endif // CANTHREAD_H
