#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "ControlCAN.h"
#include <QDebug>
#include "canparamsetting.h"
#include "protocolthrend.h"
#include "canthread.h"
#include "cansendthread.h"
#include <QMessageBox>
#include <QList>
#include <QVector>

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();
signals:
    void getPlotData(double y_data);
    void signal_canReceiveProcessing();
    void signal_sendCanMsgtoCanSendThread(QVector<bool> Array_MsgSendIndex,
                                          QVector<QString> Array_FramType,
                                          QVector<int> Array_MsgSendId,
                                          QVector<QByteArray> Array_MsgSendData,
                                          QVector<int> Array_FrameInr,long SendNumTimes,
                                          QVector<long> Array_FrameDelayTime);
    void signal_stopSendDataStatus(bool stop_senddataStatus);
    void signal_pauseSendDataStatus(bool pause_senddatatStatus);
    void signal_canDevicePara(int deviceType_signal,int debicIndex_signal,int debicCom_signal);

private slots:
    void on_pButton_CanSet_clicked();

    void on_pButton_CanStart_clicked();

    void on_pButton_ListSend_clicked();

    void displayText(VCI_CAN_OBJ *vci,DWORD dwRel);

    void on_pButton_Clear_clicked();
    void on_pButton_stopSend_clicked();

    QByteArray HexStringToByteArray(QString HexString);

    void on_pButton_Pause_clicked();

public:
    void delayms(int msec);

public slots:
    void slot_display_data(QString str_data);
    void slot_display_sendcounts(long sendcount);
    void slot_display_sendErrorWarning();
private:
    Ui::MainWindow *ui;
    CANParamSetting *CANsetting;
    CANThread *canthread;
    ProtocolThrend *protocolHand;
    QThread *thread_01;
    CANSendThread *cansendthread;
    QThread *thread_02;
public:
    QList<QString> DATA_Src;
    union
    {
        float data_f;
        quint8 data_array[4];
        quint32 data_u32;
    }DataFormatChange;
    float RateArray[36];

};

#endif // MAINWINDOW_H
