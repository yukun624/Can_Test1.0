#include "canthread.h"
#include "ControlCAN.h"
#include "mainwindow.h"
#include <QTime>
#include <QCoreApplication>
#include <QMetaType>
#include <QMutex>
#include <string.h>
#include <QString>


VCI_BOARD_INFO vbi;
CANThread::CANThread()
{
    stopped = false;
    qRegisterMetaType<VCI_CAN_OBJ>("VCI_CAN_OBJ");
    qRegisterMetaType<DWORD>("DWORD");
}

void CANThread::stop()
{
    stopped = true;
}

bool CANThread::openCAN()
{
    int nDeviceType = deviceType; /* USBCAN-2A或USBCAN-2C或CANalyst-II */
    int nDeviceInd = debicIndex; /* 第1个设备 */
    int nCANInd = debicCom; /* 第1个通道 */
    DWORD dwRel;
    dwRel = VCI_OpenDevice(nDeviceType, nDeviceInd, nCANInd);
    if(dwRel != 1)
    {
        qDebug()<<"open fail:";     //<< MB_OK<<MB_ICONQUESTION;
        return false;
    }
    else
        qDebug()<<"open success";

    dwRel = VCI_ClearBuffer(nDeviceType, nDeviceInd, nCANInd);
    dwRel = VCI_ClearBuffer(nDeviceType, nDeviceInd, nCANInd+1);
    VCI_INIT_CONFIG vic;
    vic.AccCode=0x80000008;
    vic.AccMask=0xFFFFFFFF;
    vic.Filter=1;
    vic.Mode=0;
    switch (baundRate) {
    case 10:
        vic.Timing0=0x31;
        vic.Timing1=0x1c;
        break;
    case 20:
        vic.Timing0=0x18;
        vic.Timing1=0x1c;
        break;
    case 40:
        vic.Timing0=0x87;
        vic.Timing1=0xff;
        break;
    case 50:
        vic.Timing0=0x09;
        vic.Timing1=0x1c;
        break;
    case 80:
        vic.Timing0=0x83;
        vic.Timing1=0xff;
        break;
    case 100:
        vic.Timing0=0x04;
        vic.Timing1=0x1c;
        break;
    case 125:
        vic.Timing0=0x03;
        vic.Timing1=0x1c;
        break;
    case 200:
        vic.Timing0=0x81;
        vic.Timing1=0xfa;
        break;
    case 250:
        vic.Timing0=0x01;
        vic.Timing1=0x1c;
        break;
    case 400:
        vic.Timing0=0x80;
        vic.Timing1=0xfa;
        break;
    case 500:
        vic.Timing0=0x00;
        vic.Timing1=0x1c;
        break;
    case 666:
        vic.Timing0=0x80;
        vic.Timing1=0xb6;
        break;
    case 800:
        vic.Timing0=0x00;
        vic.Timing1=0x16;
        break;
    case 1000:
        vic.Timing0=0x00;
        vic.Timing1=0x14;
        break;
    case 33:
        vic.Timing0=0x09;
        vic.Timing1=0x6f;
        break;
    case 66:
        vic.Timing0=0x04;
        vic.Timing1=0x6f;
        break;
    case 83:
        vic.Timing0=0x03;
        vic.Timing1=0x6f;
        break;
    default:
        break;
    }
    dwRel = VCI_InitCAN(nDeviceType, nDeviceInd, nCANInd, &vic);
    dwRel = VCI_InitCAN(nDeviceType, nDeviceInd, nCANInd+1, &vic);
    if(dwRel !=1)
    {
//        qDebug()<<"init fail:"<<MB_OK<<MB_ICONQUESTION;
        return false;
    }
    else
        qDebug()<<"init success";


    dwRel = VCI_ReadBoardInfo(nDeviceType, nDeviceInd, &vbi);
    if(dwRel != 1)
    {
//        qDebug()<<"get dev message fail:"<<MB_OK<<MB_ICONQUESTION;
        return false;
    }
    else
    {
        qDebug()<<"CAN通道数："<<vbi.can_Num;
        qDebug()<<"硬件版本号:"<<vbi.hw_Version;
        qDebug()<<"接口库版本号："<<vbi.in_Version;
        qDebug()<<"中断号"<<vbi.irq_Num;
    }

    if(VCI_StartCAN(nDeviceType, nDeviceInd, nCANInd) !=1)
    {
//        qDebug()<<"start"<<nCANInd<<"fail:"<<MB_OK<<MB_ICONQUESTION;
        return false;
    }
    else
        qDebug()<<"start"<<nCANInd<<"success:";

    int comid = nCANInd+1;
    if(VCI_StartCAN(nDeviceType, nDeviceInd, comid) !=1)
    {
//        qDebug()<<"start"<<comid<<"fail:"<<MB_OK<<MB_ICONQUESTION;
        return false;
    }
    else
        qDebug()<<"start"<<comid<<"success:";

    return true;
}

void CANThread::closeCAN()
{
    VCI_CloseDevice(deviceType, debicIndex);
}


void CANThread::ByteArrayReverse(uint8_t *pByteArr, uint16_t nByteCount)
{
    uint16_t i=0;
    uint8_t temp;
    for(i=0; i<nByteCount/2; i++)
    {
        temp=pByteArr[i];
        pByteArr[i]=pByteArr[nByteCount-1-i];
        pByteArr[nByteCount-1-i]=temp;
    }
}

void CANThread::stopgetData()
{
    stopped = true;
}

void CANThread::slot_can_receive_processing()
{
    while(!stopped)
    {
        bool isRateornot;
        QByteArray buf_data;
        QByteArray buf_temp;
        DWORD dwRel;
        VCI_CAN_OBJ vco[2500];
        dwRel = VCI_Receive(deviceType, debicIndex, debicCom, vco,2500,0);
        if(dwRel > 0)
        {
//             qDebug()<<dwRel;
            for(unsigned int i = 0;i<dwRel;i++)
            {
                uint32_t ID = vco[i].ID;
                DataFormatConver.data_u32=vco[i].ID;
                ByteArrayReverse(DataFormatConver.data_ByteArray,4);
                QByteArray buf_ID((const char *)DataFormatConver.data_ByteArray,4);
                //QString str_ID = QString::number(vco[i].ID,16);
                QString str_ID(buf_ID.toHex());
                QString str_DataLen= QString::number(vco[i].DataLen,16);
                QString str_buf="0x"+str_ID+" "+str_DataLen+" ";
                for(int n=0; n<8; n++)
                {
                    QString str_Data = QString::number(vco[i].Data[n],16);
                    if(str_Data.length()<2)
                    {
                        str_Data.insert(0,'0');
                    }
                    str_buf += str_Data+" ";
                }
                emit signal_display_data(str_buf);
                qDebug()<<str_buf;

            }
//            qDebug()<<"from thread slot::" <<QThread::currentThreadId();
//            emit getProtocolData(vco,dwRel);
        }
        else if(dwRel == -1)
        {
        /* USB-CAN设备不存在或USB掉线，可以调用VCI_CloseDevice并重新
        VCI_OpenDevice。如此可以达到USB-CAN设备热插拔的效果。 */
            qDebug()<<"设备不存在或USB掉线";
//            VCI_CloseDevice(deviceType, debicIndex);
//            VCI_OpenDevice(deviceType, debicIndex, debicCom);
        }
//        else
//            qDebug()<<"接收其它故障:"<<dwRel;
//        sleep(1000);
    }
    stopped = false;
}


void CANThread::sleep(unsigned int msec)
{
   QTime dieTime = QTime::currentTime().addMSecs(msec);
   while( QTime::currentTime() < dieTime )
       QCoreApplication::processEvents(QEventLoop::AllEvents, 100);
}
