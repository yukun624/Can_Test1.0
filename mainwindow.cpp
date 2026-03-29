#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QThread>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    qRegisterMetaType<QVector<bool>>("QVector<bool>");
    qRegisterMetaType<QVector<QString>>("QVector<QString>");
    qRegisterMetaType<QVector<int>>("QVector<int>");
    qRegisterMetaType<QVector<long>>("QVector<long>");
    qRegisterMetaType<QVector<QByteArray>>("QVector<QByteArray>");

    ui->pButton_ListSend->setEnabled(false);
    ui->pButton_Pause->setEnabled(false);
    CANsetting = new CANParamSetting();
    canthread = new CANThread();
    protocolHand = new ProtocolThrend();
    //ui->textEdit->document()->setMaximumBlockCount(100);
    cansendthread = new CANSendThread();

    thread_01 = new QThread();
    canthread->moveToThread(thread_01);
//    QObject::connect(canthread,&CANThread::getProtocolData,protocolHand,&ProtocolThrend::protocolHand);
    connect(thread_01,&QThread::finished,thread_01,&QObject::deleteLater);
    connect(thread_01,&QThread::finished,canthread,&CANThread::deleteLater);
    connect(canthread,&CANThread::getProtocolData,this,&MainWindow::displayText);
    connect(canthread,&CANThread::signal_display_data,this,&MainWindow::slot_display_data);
    connect(this,&MainWindow::signal_canReceiveProcessing,canthread,&CANThread::slot_can_receive_processing);
    thread_02 = new QThread();
    cansendthread->moveToThread(thread_02);
    connect(thread_02,&QThread::finished,thread_02,&QObject::deleteLater);
    connect(thread_02,&QThread::finished,cansendthread,&CANSendThread::deleteLater);
    connect(this,&MainWindow::signal_sendCanMsgtoCanSendThread,cansendthread,&CANSendThread::slot_sendDataCycle);
    connect(this,&MainWindow::signal_stopSendDataStatus,cansendthread,&CANSendThread::slot_get_stopSendDataStatus);
    connect(this,&MainWindow::signal_pauseSendDataStatus,cansendthread,&CANSendThread::slot_get_pauseSendDataStatus);
    connect(cansendthread,&CANSendThread::signal_sendconunts_to_display,this,&MainWindow::slot_display_sendcounts);
    connect(cansendthread,&CANSendThread::signal_sendErrorWarning,this,&MainWindow::slot_display_sendErrorWarning);
    connect(this,&MainWindow::signal_canDevicePara,cansendthread,&CANSendThread::slot_get_canDevicePara);

}

MainWindow::~MainWindow()
{
    canthread->stop();
    canthread->stopgetData();
    canthread->thread()->quit();
    canthread->thread()->wait();
    canthread->stop();
    cansendthread->thread()->quit();
    cansendthread->thread()->wait();
    delete ui;
}

void MainWindow::on_pButton_CanSet_clicked()//参数设置
{
    CANsetting->show();
}

void MainWindow::on_pButton_CanStart_clicked()//启动CAN
{
    if(ui->pButton_CanStart->text() == tr("CAN启动"))
    {
        canthread->deviceType = CANsetting->CANtype;
        canthread->debicIndex = CANsetting->index;
        canthread->baundRate = CANsetting->baundRate;
        canthread->debicCom = CANsetting->devicCOM;
        bool dev = canthread->openCAN();
        if(dev == true)
        {
           thread_01->start();
           thread_02->start();
           emit signal_canReceiveProcessing();
           emit signal_canDevicePara(CANsetting->CANtype,CANsetting->index,CANsetting->devicCOM);
           QMessageBox::information(this,"Title","CAN 打开成功!");
           ui->pButton_CanSet->setEnabled(false);
           ui->pButton_stopSend->setEnabled(false);
           ui->pButton_ListSend->setEnabled(true);
           ui->pButton_CanStart->setText(tr("CAN关闭"));
        }
        else
        {
           QMessageBox::warning(this,"Warning","CAN 打开失败!");
        }

    }
    else if(ui->pButton_CanStart->text() == tr("CAN关闭"))
    {
        ui->pButton_CanSet->setEnabled(true);
        ui->pButton_CanStart->setText(tr("CAN启动"));
        canthread->stop();
        canthread->closeCAN();
    }
}

void MainWindow::on_pButton_ListSend_clicked()//列表发送
{
    QVector<bool> Array_MsgSendIndex;
    QVector<int> Array_MsgSendId;
    QVector<QString> Array_FramType;
    QVector<QByteArray> Array_MsgSendData;
    QVector<int> Array_FrameInr;
    QVector<long> Array_FrameDelayTime;
    QMessageBox msgBox;
    msgBox.setWindowTitle("提示");
    msgBox.setText("确定是否开始列表发送？");
    msgBox.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
    msgBox.setDefaultButton(QMessageBox::Cancel);
    int ret = msgBox.exec();
    if(ret == QMessageBox::Cancel) return;
    ui->pButton_ListSend->setEnabled(false);
    ui->pButton_stopSend->setEnabled(true);
    ui->pButton_Pause->setEnabled(true);
    ui->SendNumTimes->setReadOnly(true);
    //帧间隔,发送次数
    int SendNumTimes = ui->SendNumTimes->text().toInt();
    //发送帧序号是否勾选
    Array_MsgSendIndex.push_back(ui->MsgSendChecked_00->isChecked());
    Array_MsgSendIndex.push_back(ui->MsgSendChecked_01->isChecked());
    Array_MsgSendIndex.push_back(ui->MsgSendChecked_02->isChecked());
    Array_MsgSendIndex.push_back(ui->MsgSendChecked_03->isChecked());
    Array_MsgSendIndex.push_back(ui->MsgSendChecked_04->isChecked());
    Array_MsgSendIndex.push_back(ui->MsgSendChecked_05->isChecked());
    Array_MsgSendIndex.push_back(ui->MsgSendChecked_06->isChecked());
    Array_MsgSendIndex.push_back(ui->MsgSendChecked_07->isChecked());
    Array_MsgSendIndex.push_back(ui->MsgSendChecked_08->isChecked());
    Array_MsgSendIndex.push_back(ui->MsgSendChecked_09->isChecked());
    Array_MsgSendIndex.push_back(ui->MsgSendChecked_10->isChecked());
    Array_MsgSendIndex.push_back(ui->MsgSendChecked_11->isChecked());
    //扩展帧or标准帧
    Array_FramType.push_back(ui->FramType_00->currentText());
    Array_FramType.push_back(ui->FramType_01->currentText());
    Array_FramType.push_back(ui->FramType_02->currentText());
    Array_FramType.push_back(ui->FramType_03->currentText());
    Array_FramType.push_back(ui->FramType_04->currentText());
    Array_FramType.push_back(ui->FramType_05->currentText());
    Array_FramType.push_back(ui->FramType_06->currentText());
    Array_FramType.push_back(ui->FramType_07->currentText());
    Array_FramType.push_back(ui->FramType_08->currentText());
    Array_FramType.push_back(ui->FramType_09->currentText());
    Array_FramType.push_back(ui->FramType_10->currentText());
    Array_FramType.push_back(ui->FramType_11->currentText());
    //发送帧ID
    Array_MsgSendId.push_back(ui->MsgSend_ID_00->text().toInt(0,16));
    Array_MsgSendId.push_back(ui->MsgSend_ID_01->text().toInt(0,16));
    Array_MsgSendId.push_back(ui->MsgSend_ID_02->text().toInt(0,16));
    Array_MsgSendId.push_back(ui->MsgSend_ID_03->text().toInt(0,16));
    Array_MsgSendId.push_back(ui->MsgSend_ID_04->text().toInt(0,16));
    Array_MsgSendId.push_back(ui->MsgSend_ID_05->text().toInt(0,16));
    Array_MsgSendId.push_back(ui->MsgSend_ID_06->text().toInt(0,16));
    Array_MsgSendId.push_back(ui->MsgSend_ID_07->text().toInt(0,16));
    Array_MsgSendId.push_back(ui->MsgSend_ID_08->text().toInt(0,16));
    Array_MsgSendId.push_back(ui->MsgSend_ID_09->text().toInt(0,16));
    Array_MsgSendId.push_back(ui->MsgSend_ID_10->text().toInt(0,16));
    Array_MsgSendId.push_back(ui->MsgSend_ID_11->text().toInt(0,16));
    //发送帧数据
    Array_MsgSendData.push_back(HexStringToByteArray(ui->MsgSend_Data_00->toPlainText()));
    Array_MsgSendData.push_back(HexStringToByteArray(ui->MsgSend_Data_01->toPlainText()));
    Array_MsgSendData.push_back(HexStringToByteArray(ui->MsgSend_Data_02->toPlainText()));
    Array_MsgSendData.push_back(HexStringToByteArray(ui->MsgSend_Data_03->toPlainText()));
    Array_MsgSendData.push_back(HexStringToByteArray(ui->MsgSend_Data_04->toPlainText()));
    Array_MsgSendData.push_back(HexStringToByteArray(ui->MsgSend_Data_05->toPlainText()));
    Array_MsgSendData.push_back(HexStringToByteArray(ui->MsgSend_Data_06->toPlainText()));
    Array_MsgSendData.push_back(HexStringToByteArray(ui->MsgSend_Data_07->toPlainText()));
    Array_MsgSendData.push_back(HexStringToByteArray(ui->MsgSend_Data_08->toPlainText()));
    Array_MsgSendData.push_back(HexStringToByteArray(ui->MsgSend_Data_09->toPlainText()));
    Array_MsgSendData.push_back(HexStringToByteArray(ui->MsgSend_Data_10->toPlainText()));
    Array_MsgSendData.push_back(HexStringToByteArray(ui->MsgSend_Data_11->toPlainText()));
    //帧间隔
    Array_FrameInr.push_back(ui->FramInr_0->text().toInt());
    Array_FrameInr.push_back(ui->FramInr_1->text().toInt());
    Array_FrameInr.push_back(ui->FramInr_2->text().toInt());
    Array_FrameInr.push_back(ui->FramInr_3->text().toInt());
    Array_FrameInr.push_back(ui->FramInr_4->text().toInt());
    Array_FrameInr.push_back(ui->FramInr_5->text().toInt());
    Array_FrameInr.push_back(ui->FramInr_6->text().toInt());
    Array_FrameInr.push_back(ui->FramInr_7->text().toInt());
    Array_FrameInr.push_back(ui->FramInr_8->text().toInt());
    Array_FrameInr.push_back(ui->FramInr_9->text().toInt());
    Array_FrameInr.push_back(ui->FramInr_10->text().toInt());
    Array_FrameInr.push_back(ui->FramInr_11->text().toInt());
    //延时时间
    Array_FrameDelayTime.push_back(ui->DelayTime_0->text().toLong());
    Array_FrameDelayTime.push_back(ui->DelayTime_1->text().toLong());
    Array_FrameDelayTime.push_back(ui->DelayTime_2->text().toLong());
    Array_FrameDelayTime.push_back(ui->DelayTime_3->text().toLong());
    Array_FrameDelayTime.push_back(ui->DelayTime_4->text().toLong());
    Array_FrameDelayTime.push_back(ui->DelayTime_5->text().toLong());
    Array_FrameDelayTime.push_back(ui->DelayTime_6->text().toLong());
    Array_FrameDelayTime.push_back(ui->DelayTime_7->text().toLong());
    Array_FrameDelayTime.push_back(ui->DelayTime_8->text().toLong());
    Array_FrameDelayTime.push_back(ui->DelayTime_9->text().toLong());
    Array_FrameDelayTime.push_back(ui->DelayTime_10->text().toLong());
    Array_FrameDelayTime.push_back(ui->DelayTime_11->text().toLong());

    emit signal_stopSendDataStatus(false);
    emit signal_pauseSendDataStatus(false);
    emit signal_sendCanMsgtoCanSendThread(Array_MsgSendIndex,
                                          Array_FramType,
                                          Array_MsgSendId,
                                          Array_MsgSendData,
                                          Array_FrameInr,SendNumTimes,Array_FrameDelayTime);


}

void MainWindow::displayText(VCI_CAN_OBJ *vci,DWORD dwRel)
{
//    qDebug()<<"from thread slot:";
    QByteArray data,temp,data_tmp;
    QString strout;
    for(unsigned int i = 0;i<dwRel;i++)
    {
        for(int j = 0;j<vci[i].DataLen;j++)
        {
            temp.append(vci[i].Data[j]);
            data.append(temp.toHex());
            temp.clear();
        }
        QString str=data.data();
        for(int i=0;i<str.length();i+=2)
        {
            QString s=str.mid(i,2);
            strout+=s;
            strout+=" ";
        }
        //qDebug()<<strout;
        DATA_Src << strout;
        data.clear();
        str.clear(); 
    }
    ui->textEdit_receive->setText(strout.toUpper());
    strout.clear();
}


void MainWindow::on_pButton_Clear_clicked()
{
    ui->textEdit_receive->clear();
}

QByteArray MainWindow::HexStringToByteArray(QString HexString)
{
    bool ok;
        QByteArray ret;
        HexString = HexString.trimmed();
        HexString = HexString.simplified();
        QStringList sl = HexString.split(" ");

        foreach (QString s, sl) {
            if(!s.isEmpty())
            {
                char c = s.toInt(&ok,16)&0xFF;
                if(ok){
                    ret.append(c);
                }else{
                    qDebug()<<"非法的16进制字符："<<s;
                    QMessageBox::warning(0,tr("错误："),QString("非法的16进制字符: \"%1\"").arg(s));
                }
            }
        }
        qDebug()<<ret;
        return ret;

}

void MainWindow::delayms(int msec)
{
    QEventLoop loop;
    QTimer::singleShot(msec,&loop,SLOT(quit()));
    loop.exec();
}


void MainWindow::slot_display_data(QString str_data)
{
    ui->textEdit_receive->append(str_data.toUpper());
}

void MainWindow::slot_display_sendcounts(long sendcount)
{
    ui->SendCounts_display->setText(QString::number(sendcount,10));
}

void MainWindow::slot_display_sendErrorWarning()
{
    QMessageBox::warning(this,"Warning","CAN 发送失败!");
}


void MainWindow::on_pButton_stopSend_clicked()
{
    emit signal_stopSendDataStatus(true);
    ui->pButton_ListSend->setEnabled(true);
    ui->SendNumTimes->setReadOnly(false);
    ui->SendCounts_display->clear();
//    ui->pButton_stopSend->setEnabled(false);
    //if(sendcount>0) sendcount--;
}

void MainWindow::on_pButton_Pause_clicked()
{
    ui->pButton_Pause->setEnabled(false);
    ui->pButton_ListSend->setEnabled(true);
    ui->SendNumTimes->setReadOnly(false);
    emit signal_pauseSendDataStatus(true);
}
