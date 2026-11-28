#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/**
 * @brief One immutable PCM packet with an exact in-flight reservation
 * @chinese 带精确在途额度的不可变PCM包
 */
@interface TSAIPCMInputPacket : NSObject
/**
 * @brief Frozen input bytes
 * @chinese 冻结的输入字节
 * @discussion
 * [EN]: Copied only after the owning budget admits the packet.
 * [CN]: 仅在所属预算准入后复制。
 * @note
 * [EN]: SDK-owned memory after consumption is outside this host budget.
 * [CN]: 消费后SDK自身持有的内存不属于此宿主预算。
 */
@property (nonatomic, copy, readonly) NSData *data;
/**
 * @brief Return this packet's reservation once
 * @chinese 恰好一次归还本包额度
 */
- (void)releaseReservation;
@end

/**
 * @brief Thread-safe bounded admission before holding or dispatching PCM
 * @chinese 在持有PCM或投递队列前进行线程安全有界准入
 * @discussion
 * [EN]: Each task owns a distinct budget. Closing rejects new packets;
 * outstanding packets keep their reservations until consumed or released.
 * [CN]: 每任务持有独立预算。关闭仅拒绝新包，旧包消费或释放前仍持有额度。
 */
@interface TSAIPCMInputBudget : NSObject
/**
 * @brief Frozen byte capacity
 * @chinese 冻结的字节上限
 * @discussion
 * [EN]: Set once during construction.
 * [CN]: 构造时设置一次。
 * @note
 * [EN]: Does not grow when configuration changes later.
 * [CN]: 配置后续变化不会扩大此预算。
 */
@property (nonatomic, assign, readonly) NSUInteger capacity;
/**
 * @brief Bytes still held by reserved packets
 * @chinese 仍由已准入包持有的字节数
 * @discussion
 * [EN]: Read under the same lock used for admission and release.
 * [CN]: 与准入和归还使用同一把锁读取。
 * @note
 * [EN]: Closing does not reset outstanding reservations.
 * [CN]: 关闭不会重置在途额度。
 */
@property (nonatomic, assign, readonly) NSUInteger reservedByteCount;
/**
 * @brief Number of packets still holding reservations
 * @chinese 仍持有额度的包数
 * @discussion
 * [EN]: Empty EOF packets also occupy one packet slot.
 * [CN]: 空EOF包也占用一个包名额。
 * @note
 * [EN]: At most 1,024 packets can be admitted concurrently.
 * [CN]: 同时最多准入1024个包。
 */
@property (nonatomic, assign, readonly) NSUInteger reservedPacketCount;
/**
 * @brief Create a budget with a maximum 64,000-byte packet
 * @chinese 创建单包最多64000字节的预算
 * @param capacity
 * EN: Total PCM bytes allowed.
 * CN: 允许持有的PCM总字节数。
 * @return
 * EN: A new independent budget.
 * CN: 独立的新预算。
 */
- (instancetype)initWithCapacity:(NSUInteger)capacity;
/**
 * @brief Reserve before copying input; reject invalid or excess PCM
 * @chinese 复制输入前预留额度，拒绝非法或超限PCM
 * @param data
 * EN: Nullable, even-length Int16 PCM.
 * CN: 可空且按Int16对齐的PCM。
 * @return
 * EN: Reserved packet, or nil without retaining input.
 * CN: 已准入包，拒绝时为空且不持有输入。
 */
- (nullable TSAIPCMInputPacket *)reserveData:(nullable NSData *)data;
/**
 * @brief Claim at most one overload notification for this budget
 * @chinese 本预算最多领取一次过载通知
 * @return
 * EN: YES only for the first notification while open.
 * CN: 仅未关闭预算的首次通知返回YES。
 */
- (BOOL)claimFailureNotification;
/**
 * @brief Reject new input without resetting outstanding leases
 * @chinese 拒绝新输入，不重置在途租约
 */
- (void)close;
@end

NS_ASSUME_NONNULL_END
