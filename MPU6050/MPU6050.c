#include <stm32f4xx.h>
#include "MyI2C.h"
#include "main.h"
#include "math.h"
#define	MPU6050_SMPLRT_DIV		0x19
#define	MPU6050_CONFIG			0x1A
#define	MPU6050_GYRO_CONFIG		0x1B
#define	MPU6050_ACCEL_CONFIG	0x1C

#define	MPU6050_ACCEL_XOUT_H	0x3B
#define	MPU6050_ACCEL_XOUT_L	0x3C
#define	MPU6050_ACCEL_YOUT_H	0x3D
#define	MPU6050_ACCEL_YOUT_L	0x3E
#define	MPU6050_ACCEL_ZOUT_H	0x3F
#define	MPU6050_ACCEL_ZOUT_L	0x40
#define	MPU6050_TEMP_OUT_H		0x41
#define	MPU6050_TEMP_OUT_L		0x42
#define	MPU6050_GYRO_XOUT_H		0x43
#define	MPU6050_GYRO_XOUT_L		0x44
#define	MPU6050_GYRO_YOUT_H		0x45
#define	MPU6050_GYRO_YOUT_L		0x46
#define	MPU6050_GYRO_ZOUT_H		0x47
#define	MPU6050_GYRO_ZOUT_L		0x48

#define	MPU6050_PWR_MGMT_1		0x6B
#define	MPU6050_PWR_MGMT_2		0x6C
#define	MPU6050_WHO_AM_I		0x75


#define MPU6050_ADDRESS		0xD0		//MPU6050?I2C????
/**
  * ?    ?:MPU6050????
  * ?    ?:RegAddress ?????,??:??MPU6050????????
  * ?    ?:Data ?????????,??:0x00~0xFF
  * ? ? ?:?
  */
void MPU6050_WriteReg(uint8_t RegAddress, uint8_t Data)
{
	MyI2C_Start();						//I2C??
	MyI2C_SendByte(MPU6050_ADDRESS);	//??????,????0,??????
	MyI2C_ReceiveAck();					//????
	MyI2C_SendByte(RegAddress);			//???????
	MyI2C_ReceiveAck();					//????
	MyI2C_SendByte(Data);				//???????????
	MyI2C_ReceiveAck();					//????
	MyI2C_Stop();						//I2C??
  }

/**
  * ?    ?:MPU6050????
  * ?    ?:RegAddress ?????,??:??MPU6050????????
  * ? ? ?:????????,??:0x00~0xFF
  */
uint8_t MPU6050_ReadReg(uint8_t RegAddress)
{
	uint8_t Data;
	
	MyI2C_Start();						//I2C??
	MyI2C_SendByte(MPU6050_ADDRESS);	//??????,????0,??????
	MyI2C_ReceiveAck();					//????
	MyI2C_SendByte(RegAddress);			//???????
	MyI2C_ReceiveAck();					//????
	
	MyI2C_Start();						//I2C????
	MyI2C_SendByte(MPU6050_ADDRESS | 0x01);	//??????,????1,??????
	MyI2C_ReceiveAck();					//????
	Data = MyI2C_ReceiveByte();			//??????????
	MyI2C_SendAck(1);					//????,??????,?????????
	MyI2C_Stop();						//I2C??
	
	return Data;
}

/**
  * ?    ?:MPU6050???
  * ?    ?:?
  * ? ? ?:?
  */
void MPU6050_Init(void)
{
	MyI2C_Init();									//???????I2C
	
	/*MPU6050??????,????MPU6050??????????,??????????????*/
	MPU6050_WriteReg(MPU6050_PWR_MGMT_1, 0x01);		//???????1,??????,??????X????
	MPU6050_WriteReg(MPU6050_PWR_MGMT_2, 0x00);		//???????2,?????0,???????
	MPU6050_WriteReg(MPU6050_SMPLRT_DIV, 0x09);		//频率
	MPU6050_WriteReg(MPU6050_CONFIG, 0x06);			//?????,??DLPF
	MPU6050_WriteReg(MPU6050_GYRO_CONFIG, 0x18);	//????????,??????�2000�/s
	MPU6050_WriteReg(MPU6050_ACCEL_CONFIG, 0x18);	//?????????,??????�16g
}
int MPU6050_Read(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *buf)// ??????????len???,??dmp
{
    MyI2C_Start();
    MyI2C_SendByte(addr << 1);
    MyI2C_ReceiveAck();
    MyI2C_SendByte(reg);
    MyI2C_ReceiveAck();
    MyI2C_Start();
    MyI2C_SendByte((addr << 1)+1);
    MyI2C_ReceiveAck();
    while (len) {
        if (len == 1)
		{
            *buf = MyI2C_ReceiveByte();
			MyI2C_SendAck(1);
		}
        else
		{
            *buf = MyI2C_ReceiveByte();
			MyI2C_SendAck(0);
		}
        buf++;
        len--;
    }
	MyI2C_Stop();
	return 0;
}

/**
  * ?    ?:MPU6050??ID?
  * ?    ?:?
  * ? ? ?:MPU6050?ID?
  */
uint8_t MPU6050_GetID(void)
{
	return MPU6050_ReadReg(MPU6050_WHO_AM_I);		//??WHO_AM_I?????
}



int MPU6050_Write(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *data) //??????len???,??dmp
{
	int i;
    MyI2C_Start();
    MyI2C_SendByte(addr << 1);
    MyI2C_ReceiveAck();
    MyI2C_SendByte(reg);
    MyI2C_ReceiveAck();
	for (i = 0; i < len; i++) 
	{
        MyI2C_SendByte(data[i]);
        MyI2C_ReceiveAck();
    }
    MyI2C_Stop();
	return 0;
}
#include "inv_mpu_dmp_motion_driver.h"
#include "inv_mpu.h"

#define q30  1073741824.0f //????????

#define DEFAULT_MPU_HZ  (200) //DMP????200Hz

short gyro[3], accel[3], sensors; //????DMP_FIFO

float q0,q1,q2,q3;
static signed char gyro_orientation[9] = { 1, 0, 0,  //????
                                           0, 1, 0,
                                           0, 0, 1};

static  unsigned short inv_row_2_scale(const signed char *row) //?????DMP
{
    unsigned short b;

    if (row[0] > 0)
        b = 0;
    else if (row[0] < 0)
        b = 4;
    else if (row[1] > 0)
        b = 1;
    else if (row[1] < 0)
        b = 5;
    else if (row[2] > 0)
        b = 2;
    else if (row[2] < 0)
        b = 6;
    else
        b = 7;      // error
    return b;

}


static  unsigned short inv_orientation_matrix_to_scalar(
    const signed char *mtx) //?????DMP
{
    unsigned short scalar;
    scalar = inv_row_2_scale(mtx);
    scalar |= inv_row_2_scale(mtx + 3) << 3;
    scalar |= inv_row_2_scale(mtx + 6) << 6;

    return scalar;

}

static void run_self_test(void) //?????DMP
{
    int result;
    long gyro[3], accel[3];

    result = mpu_run_self_test(gyro, accel);
    if (result == 0x7) {
        /* Test passed. We can trust the gyro data here, so let's push it down
         * to the DMP.
         */
        float sens;
        unsigned short accel_sens;
        mpu_get_gyro_sens(&sens);
        gyro[0] = (long)(gyro[0] * sens);
        gyro[1] = (long)(gyro[1] * sens);
        gyro[2] = (long)(gyro[2] * sens);
        dmp_set_gyro_bias(gyro);
        mpu_get_accel_sens(&accel_sens);
        accel[0] *= accel_sens;
        accel[1] *= accel_sens;
        accel[2] *= accel_sens;
        dmp_set_accel_bias(accel);
        Serial_Printf("setting bias succesfully ......\r\n");
    }

}



void DMP_Init(void)
{ 
    u8 temp[1]={0};
    temp[0] = MPU6050_GetID();          // 读取MPU6050设备ID
    if(temp[0]!=0x68) 
		{
		Serial_Printf("MPU6050 not found, skip DMP init\r\n");
    return;  
			
		}// 直接返回，不影响电机 // 校验设备ID是否为0x68（正常值），错误则系统复位

    // 主初始化流程
    if(!mpu_init()) // 成功返回0，初始化MPU6050底层,与步骤7相呼应
    {
        // 配置传感器使能状态
        if(!mpu_set_sensors(INV_XYZ_GYRO | INV_XYZ_ACCEL)) {} // 启用陀螺仪和加速度计的三轴数据
        
        // FIFO配置
        if(!mpu_configure_fifo(INV_XYZ_GYRO | INV_XYZ_ACCEL)) {} // 配置FIFO存储陀螺仪和加速度计数据
        
        // 采样率设置
        if(!mpu_set_sample_rate(DEFAULT_MPU_HZ)) {} // 设置采样率为默认值（典型值如100Hz）
        
        // DMP固件加载
        if(!dmp_load_motion_driver_firmware()) {} // 加载DMP运动驱动固件
        
        // 方向矩阵配置
        if(!dmp_set_orientation(inv_orientation_matrix_to_scalar(gyro_orientation))) {} // 设置传感器方向校准矩阵
        
        // 启用DMP特性
        if(!dmp_enable_feature(DMP_FEATURE_6X_LP_QUAT | DMP_FEATURE_TAP |  // 启用6轴低功耗四元数 | 敲击检测
                DMP_FEATURE_ANDROID_ORIENT | DMP_FEATURE_SEND_RAW_ACCEL |   // Android方向识别 | 原始加速度数据
                DMP_FEATURE_SEND_CAL_GYRO | DMP_FEATURE_GYRO_CAL)) {}       // 校准后的陀螺仪数据 | 陀螺仪校准
        
        // FIFO速率设置
        if(!dmp_set_fifo_rate(DEFAULT_MPU_HZ)) {} // 设置DMP输出速率与采样率同步
        
        run_self_test(); // 运行自检程序（校准传感器）
        
        // 启用DMP
        if(!mpu_set_dmp_state(1)) {Serial_Printf("******************");} // 激活DMP功能（1=启用，0=关闭）
    }

}

void Overall_Init(void)
{
MPU6050_Init();
mpu_init();
DMP_Init();
}

u8 MPU6050_DMP_Get_Data(float *pitch, float *roll, float *yaw)
{
    unsigned long sensor_timestamp;
    unsigned char more;
    long quat[4];
    
    // ?DMP FIFO???????
    if (dmp_read_fifo(gyro, accel, quat, &sensor_timestamp, &sensors, &more))
		{
        return 1;
		}

    // ???????(q30?????)
    if (sensors & INV_WXYZ_QUAT) 
    {
        q0 = quat[0] / q30;
        q1 = quat[1] / q30;
        q2 = quat[2] / q30;
        q3 = quat[3] / q30;

        // ?????(??:?)
        *pitch = asin(-2 * q1 * q3 + 2 * q0 * q2) * 57.3;  // ???
        *roll  = atan2(2 * q2 * q3 + 2 * q0 * q1, 
                      -2 * q1 * q1 - 2 * q2 * q2 + 1) * 57.3;  // ???
        *yaw   = atan2(2 * (q1 * q2 + q0 * q3),
                       q0 * q0 + q1 * q1 - q2 * q2 - q3 * q3) * 57.3;  // ???
    }
    else {
        return 2;
    }
    
    return 0;
}



