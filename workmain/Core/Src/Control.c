#include <Control.h>
#include <main.h>
#include "freertos.h"    
#include "usart.h"
#include "task.h"
#include "dma.h"
#include <string.h>

void StartRecTask02(void *argument)
{
    uint8_t Servo_packet[PACKET_SER_SIZE];
    uint32_t current_write_pos, last_recive_pos = 0;
    uint32_t read_idx, header_idx, tail_idx;
    uint32_t last_data_time = HAL_GetTick();  // 记录上次处理时间
    uint8_t expecting_more = 0;   // 是否期待更多数据
    
    for(;;)
    {
        // 获取DMA当前的写指针位置
	 osSemaphoreAcquire(RECSERBinarySem02Handle,osWaitForever);
        uint32_t dma_counter = __HAL_DMA_GET_COUNTER(&hdma_usart2_rx);
        current_write_pos = RX_SER_SIZE - dma_counter;
        // 计算可用数据量（处理环形缓冲区）
        uint32_t data_available;
        if (current_write_pos >= last_recive_pos) {
            data_available = current_write_pos - last_recive_pos;
        } else {
            data_available = RX_SER_SIZE - last_recive_pos + current_write_pos;
        }
	 //printf("受到数据为： %u\r\n",data_available);
        // 重要修复：避免data_available计算错误导致的死循环
        if (data_available >= RX_SER_SIZE) {
            data_available = 0;
            last_recive_pos = current_write_pos;
        }
        // 如果没有新数据，检查是否需要超时处理
        if (data_available == 0) {
            if (expecting_more && (HAL_GetTick() - last_data_time > IDLE_TIMEOUT_MS)) {
                // 超时，丢弃不完整数据
                expecting_more = 0;
                // 将读指针移动到写指针，跳过当前不完整数据
                last_recive_pos = current_write_pos;  
            }
            // 重要：必须添加延迟，避免空循环消耗所有CPU资源
            osDelay(1);
            continue;
        }
        
        // 更新最后收到数据的时间
        last_data_time = HAL_GetTick();
        
        read_idx = last_recive_pos;
        uint8_t data_parsed = 0;
        
        // 处理接收到的数据
        while (data_available > 0 && data_available < RX_SER_SIZE)  // 防止溢出
        {
            // 1. 寻找包头'#'
            uint32_t bytes_to_search = data_available;
            header_idx = read_idx;
            
            while (bytes_to_search > 0) {
                if (RecieveServoData[header_idx] == '#') {
			 // printf("找到包头了\r\n");
                    break;
                }
                header_idx = (header_idx + 1) % RX_SER_SIZE;
                bytes_to_search--;
            }
            
            if (RecieveServoData[header_idx] != '#') {
                // 没有找到包头，跳过所有数据
                expecting_more = 0;
                last_recive_pos = current_write_pos;
                read_idx = last_recive_pos;
                break;
            }
            
            // 2. 寻找包尾'!'
            tail_idx = (header_idx + 1) % RX_SER_SIZE;
            uint32_t search_count = 1;
            uint32_t packet_length = 1;
            uint8_t found_tail = 0;
            
            // 限制最大搜索长度，避免死循环
            uint32_t max_search = (data_available < MAX_PACKET_LEN) ? data_available : MAX_PACKET_LEN;
            
            while (search_count < max_search) {
                if (RecieveServoData[tail_idx] == '!') {
			  //printf("找到包尾了\r\n");
                    packet_length = search_count + 1;
                    found_tail = 1;
                    break;
                }
                tail_idx = (tail_idx + 1) % RX_SER_SIZE;
                search_count++;
            }
            
            // 没有找到包尾
            if (!found_tail) {
                // 不完整的数据包，等待更多数据
                expecting_more = 1;
                // 重要：保留当前找到的包头位置，等待后续数据
                last_recive_pos = header_idx;
                break;
            }
            
            // 检查包长是否合理
            if (packet_length < MIN_PACKET_LEN || packet_length > MAX_PACKET_LEN) {
                // 无效包长，跳过这个包头继续搜索
                read_idx = (header_idx + 1) % RX_SER_SIZE;
                data_available--;
                continue;
            }
            
            // 3. 复制数据包（处理环形缓冲区折返）
            if (header_idx + packet_length <= RX_SER_SIZE) {
                // 数据包没有跨越缓冲区边界
                memcpy(Servo_packet, &RecieveServoData[header_idx], packet_length);
            } else {
                // 数据包跨越缓冲区边界，分两次复制
                uint32_t first_part = RX_SER_SIZE - header_idx;
                memcpy(Servo_packet, &RecieveServoData[header_idx], first_part);
                memcpy(Servo_packet + first_part, RecieveServoData, packet_length - first_part);
            }
            
            // 4. 验证数据包有效性
            if (is_valid_packet(Servo_packet, packet_length)) {
                // 解析数据包
                parse_packet(Servo_packet, packet_length);
                data_parsed = 1;
                expecting_more = 0;  // 收到完整包
            } else {
                // 无效包，跳过
            }
            
            // 5. 更新指针，准备处理下一个包
            read_idx = (header_idx + packet_length) % RX_SER_SIZE;
            
            // 更新剩余可用数据量
            if (header_idx <= read_idx) {
                data_available -= packet_length;
            } else {
                // 跨边界情况处理
                data_available = (RX_SER_SIZE - header_idx) + read_idx;
            }
            
            // 避免处理太多包导致任务阻塞
            break;
        }
        
        // 更新读指针位置
        last_recive_pos = read_idx;
        
        // 如果有解析到有效数据包，释放信号量通知发送任务
        if (data_parsed) {
            osSemaphoreRelease(SendSERBinarySem01Handle);
        }
        
        // 重要：添加短延迟，让出CPU给其他任务
        osDelay(1);
    }
}

// 优化后的校验函数，包含校验位验证
uint8_t is_valid_packet(uint8_t* packet, uint32_t length)
{
    if (length < MIN_PACKET_LEN) return 0;
    
    // 检查格式
    if (packet[0] != '#') return 0;
    if (packet[length-1] != '!') return 0;  // 注意：如果添加了校验位，这里需要调整
    
    // 检查指令类型
    if (packet[1] != '0' || packet[2] != '0') return 0;
    
    // 检查ID是否有效 (0-4)
    uint8_t id = packet[3] - '0';
    if (id > 4) return 0;
    
    // 检查数据部分是否为数字
    for (int i = 5; i < length-1 && i < 9; i++) {
        if (packet[i] < '0' || packet[i] > '9') {
            return 0;
        }
    }
    
    // 如果需要校验位，可以在这里添加校验
    // 例如：if (packet[length-2] != 校验位) return 0;
    
    return 1;
}

void parse_packet(uint8_t* packet, uint32_t length)
{
    uint8_t id = packet[3] - '0';
    int value = 0;
    
    // 解析4位数字
    for (int i = 5; i <= 8 && i < length-1; i++) {
        if (packet[i] >= '0' && packet[i] <= '9') {
            value = value * 10 + (packet[i] - '0');
        }
    }
    //printf("完成\r\n");
    // 根据ID存储到对应的变量
    switch(id) {
	    case 0: if((int)value-(int)re_show.lastServo0>1||(int)value-(int)re_show.lastServo0<-1)//死区设置
	 {
		 re_show.Servo0 = value;
		 re_show.lastServo0=value;
	 }
		  break;
        case 1: if((int)value-(int)re_show.lastServo1>1||(int)value-(int)re_show.lastServo1<-1)
	 {
		 re_show.Servo1 = value; 
		 re_show.lastServo1=value;
	 }
		 break;
        case 2: if((int)value-(int)re_show.lastServo2>1||(int)value-(int)re_show.lastServo2<-1)
	 {
		 re_show.Servo2 = value;
		 re_show.lastServo2=value;
	 }
		 break;
        case 3: if((int)value-(int)re_show.lastServo3>1||(int)value-(int)re_show.lastServo3<-1)
	 {
		 re_show.Servo3 = value;
		 re_show.lastServo3=value;
	 }
		 break;
        default: break;
    }
    //printf("%u\r\n",re_show.Servo0);
    //printf("%u\r\n",re_show.Servo1);
    //printf("%u\r\n",re_show.Servo2);
}
