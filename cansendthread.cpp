#include "cansendthread.h"
#include <QTimer>

CANSendThread::CANSendThread(QObject *parent) : QObject(parent)
{
    sendcount = 0;
    FramType_int = 0;
    stop_senddata = false;
    pause_senddata = false;
    MsgIndex = 0;
    CurCnt = 0;
    CurFramClyles = 0;

}

void CANSendThread::sendData(int ID, int FramType, QByteArray &ch)
{
    int count = ch.length();
    int temp1 = count /8;
    int temp2 = count %8;
    if(temp2>0)
        count = temp1+1;
    else
        count = temp1;
    DWORD dwRel;
    VCI_CAN_OBJ vco[3];
    int i=0;
    for(;i<temp1;i++)
    {
        vco[i].ID =ID ;
        vco[i].RemoteFlag = 0;
        vco[i].ExternFlag = FramType;
        vco[i].DataLen = 8;
        for(int n = 0; n<8; n++)
        {
            vco[i].Data[n] = 0;
        }
        for(int j = 0;j<8;j++)
            vco[i].Data[j] = ch.at(j);
    }
    if(temp2>0)
    {
        vco[i].ID = ID;
        vco[i].RemoteFlag = 0;
        vco[i].ExternFlag = FramType;
        vco[i].DataLen = temp2;
        for(int n = 0; n<8; n++)
        {
            vco[i].Data[n] = 0;
        }
        for(int j = 0;j<temp2;j++)
            vco[i].Data[j] = ch.at(j);
    }
    dwRel = VCI_Transmit(deviceType, debicIndex, debicCom, vco,count);
    if(dwRel>0)
        qDebug()<<"发送帧数："+dwRel;
    else
    {
        qDebug()<<"发送错误："+dwRel;
        emit signal_sendErrorWarning();
        stop_senddata = true;
    }
}

void CANSendThread::delayms(int msec)
{
    QTime dieTime = QTime::currentTime().addMSecs(msec);
    while( QTime::currentTime() < dieTime )
        QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
//    QThread::msleep(msec);
}

void CANSendThread::stop()
{
    MsgIndex = 0;
    CurCnt = 0;
    sendcount = 0;
    emit signal_sendconunts_to_display(sendcount);
}

CANSendThread::slot_sendDataCycle(QVector<bool> Array_MsgSendIndex,
                                  QVector<QString> Array_FramType,
                                  QVector<int> Array_MsgSendId,
                                  QVector<QByteArray> Array_MsgSendData,
                                  QVector<int> Array_FrameInr,long SendNumTimes,
                                  QVector<long> Array_FrameDelayTime)
{
    int i,j;

    while((sendcount < SendNumTimes || SendNumTimes<0)
          && (stop_senddata==false) && (pause_senddata==false))
    {
        for(i=MsgIndex; i<Array_MsgSendIndex.size(); i++)
        {
            if(Array_MsgSendIndex.at(i))
            {
                if(Array_FramType.at(i) == QString("标准帧"))
                {
                    FramType_int = 0;
                }
                else
                {
                    FramType_int = 1;
                }
                qDebug()<<"data"<<Array_MsgSendData.at(i);
                //data = QByteArray::fromHex(data);
                //char* str = data.data();
                //qDebug()<<"str"<<str;
                //第i个can帧，以帧间隔循环发送，直至延时时间结束，停止发送。
                CurFramClyles = (Array_FrameDelayTime.at(i)*1000)/Array_FrameInr.at(i);
                j = CurCnt;
                while(stop_senddata==false && pause_senddata == false && j < CurFramClyles)
                {
                    sendData(Array_MsgSendId[i],FramType_int,Array_MsgSendData[i]);
                    delayms(Array_FrameInr.at(i));
                    j++;

                }
                if(pause_senddata==true) //暂停发送
                {
                    MsgIndex = i;
                    CurCnt = j-1;
                    break; //跳出for循环：停止遍历CAN序列列表
                }
                else{
                    CurCnt = 0;
                }
            }

        }        
        sendcount++;
        if(pause_senddata==true)
        {
            sendcount -= 1;
        }
        else{
            MsgIndex = 0;
        }
        emit signal_sendconunts_to_display(sendcount);
    }
    if(stop_senddata==true)
    {
        MsgIndex = 0;
        CurCnt = 0;
        sendcount = 0;
        emit signal_sendconunts_to_display(sendcount);
    }

}

CANSendThread::slot_get_stopSendDataStatus(bool stop_senddataStatus)
{
    stop_senddata = stop_senddataStatus;
    if(stop_senddata==true){
      stop();
    }
}

CANSendThread::slot_get_pauseSendDataStatus(bool pause_senddataStatus)
{
    pause_senddata = pause_senddataStatus;
}

CANSendThread::slot_get_canDevicePara(int deviceType_Val, int debicIndex_Val, int debicCom_Val)
{
    deviceType = deviceType_Val;
    debicIndex = debicIndex_Val;
    debicCom = debicCom_Val;
}
