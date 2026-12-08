#import "TSCardCatalog.h"

@implementation TSCardCatalog

#pragma mark - 公开方法

+ (NSString *)titleForGroup:(TSCardGroup)group {
    switch (group) {
    case TSCardGroupWallet:
        return NSLocalizedString(@"ecard.wallet", nil);
    case TSCardGroupBusiness:
        return NSLocalizedString(@"ecard.business", nil);
    case TSCardGroupTitan:
        return @"Titan";
    case TSCardGroupAll:
        return NSLocalizedString(@"ecard.all", nil);
    }
    return @"";
}

+ (TSCardGroup)groupForType:(TSECardType)type {
    if ([[TSECardModel allWalletCardTypes] containsObject:@(type)]) {
        return TSCardGroupWallet;
    }
    if ([[TSECardModel allBusinessCardTypes] containsObject:@(type)]) {
        return TSCardGroupBusiness;
    }
#ifdef TS_ECARD_HAS_TITAN_QR_API
    if ([[self candidateTypesForGroup:TSCardGroupTitan] containsObject:@(type)]) {
        return TSCardGroupTitan;
    }
#endif
    return TSCardGroupAll;
}

+ (NSArray<NSNumber *> *)candidateTypesForGroup:(TSCardGroup)group {
    if (group == TSCardGroupWallet) {
        return [TSECardModel allWalletCardTypes];
    }
    if (group == TSCardGroupBusiness) {
        NSMutableArray *types = [[TSECardModel allBusinessCardTypes] mutableCopy];
        // 这两个类型只存在于 Fit 的上报卡位，新平台没有对应的线协议类型。
        [types removeObjectsInArray:@[ @(TSECardTypeZaloBusiness), @(TSECardTypeNucleicAcid) ]];
        return types;
    }
#ifdef TS_ECARD_HAS_TITAN_QR_API
    if (group == TSCardGroupTitan) {
        return
            @[ @(TSECardTypeTitanUPI), @(TSECardTypeTitanWiFi), @(TSECardTypeTitanMovie), @(TSECardTypeTitanCustom) ];
    }
#endif
    return @[];
}

+ (BOOL)isCustomType:(TSECardType)type {
#ifdef TS_ECARD_HAS_TITAN_QR_API
    if (type == TSECardTypeTitanCustom) {
        return YES;
    }
#endif
    return type == TSECardTypeCustomPay || type == TSECardTypeCustomBusiness;
}

+ (NSString *)nameOfCard:(TSECardModel *)card {
#ifdef TS_ECARD_HAS_TITAN_QR_API
    if ([card respondsToSelector:@selector(cardName)]) {
        return card.cardName;
    }
#endif
    return nil;
}

+ (TSECardModel *)recordMatching:(TSECardModel *)card inRecords:(NSArray<TSECardModel *> *)records {
    return [self recordWithType:card.cardType name:[self nameOfCard:card] inRecords:records];
}

+ (TSECardModel *)recordWithType:(TSECardType)type name:(NSString *)name inRecords:(NSArray<TSECardModel *> *)records {
    for (TSECardModel *record in records) {
        if (record.cardType != type) {
            continue;
        }
        // 匿名使用空串归一化，禁止用内容哈希或列表位置推断名称。
        if (![self isCustomType:type] || [([self nameOfCard:record] ?: @"") isEqualToString:(name ?: @"")]) {
            return record;
        }
    }
    return nil;
}

+ (NSString *)titleForCard:(TSECardModel *)card {
    if (![self isCustomType:card.cardType]) {
        return [self titleForType:card.cardType];
    }
    NSString *name = [self nameOfCard:card];
    return name.length ? name : NSLocalizedString(@"ecard.unnamed", nil);
}

+ (NSString *)titleForType:(TSECardType)type {
    switch (type) {
    case TSECardTypeWechatPay:
        return NSLocalizedString(@"ecard.wechatPay", nil);
    case TSECardTypeAlipay:
        return NSLocalizedString(@"ecard.aliPay", nil);
    case TSECardTypeCustomPay:
        return NSLocalizedString(@"ecard.customPay", nil);
    case TSECardTypeWechat:
        return NSLocalizedString(@"ecard.wechatCard", nil);
    case TSECardTypeAlipayBusiness:
        return NSLocalizedString(@"ecard.aliCard", nil);
    case TSECardTypeEmail:
        return NSLocalizedString(@"ecard.email", nil);
    case TSECardTypePhone:
        return NSLocalizedString(@"ecard.phone", nil);
    case TSECardTypeNucleicAcid:
        return NSLocalizedString(@"ecard.healthCode", nil);
    case TSECardTypeCustomBusiness:
        return NSLocalizedString(@"ecard.customCard", nil);
#ifdef TS_ECARD_HAS_TITAN_QR_API
    case TSECardTypeTitanUPI:
        return @"UPI";
    case TSECardTypeTitanWiFi:
        return @"Wi-Fi";
    case TSECardTypeTitanMovie:
        return @"Movie";
    case TSECardTypeTitanCustom:
        return NSLocalizedString(@"ecard.customQR", nil);
#endif
    default:
        break;
    }
    NSString *brand = [self brandForType:type];
    NSString *format = [self groupForType:type] == TSCardGroupWallet ? NSLocalizedString(@"ecard.walletFormat", nil)
                                                                     : NSLocalizedString(@"ecard.businessFormat", nil);
    return brand ? [NSString stringWithFormat:format, brand] : NSLocalizedString(@"ecard.unknown", nil);
}

+ (NSString *)symbolForType:(TSECardType)type {
    if (type == TSECardTypeWechatPay) {
        return @"bubble.left.and.bubble.right.fill";
    }
    if (type == TSECardTypeEmail) {
        return @"envelope";
    }
#ifdef TS_ECARD_HAS_TITAN_QR_API
    if (type == TSECardTypeTitanWiFi) {
        return @"wifi";
    }
    if (type == TSECardTypeTitanMovie) {
        return @"ticket";
    }
#endif
    switch ([self groupForType:type]) {
    case TSCardGroupWallet:
        return @"creditcard";
    case TSCardGroupBusiness:
        return @"person.text.rectangle";
    default:
        return @"qrcode";
    }
}

#pragma mark - 私有方法

// 品牌文字在各语言共用，收款码和名片的后缀由本地化格式决定。
+ (NSString *)brandForType:(TSECardType)type {
    switch (type) {
    case TSECardTypePayPal:
        return @"PayPal";
    case TSECardTypeQQPay:
    case TSECardTypeQQ:
        return @"QQ";
    case TSECardTypePaytm:
        return @"Paytm";
    case TSECardTypePhonePe:
        return @"PhonePe";
    case TSECardTypeGPay:
        return @"Google Pay";
    case TSECardTypeBHIM:
        return @"BHIM";
    case TSECardTypeMomo:
        return @"MoMo";
    case TSECardTypeZalo:
    case TSECardTypeZaloBusiness:
        return @"Zalo";
    case TSECardTypeFacebook:
        return @"Facebook";
    case TSECardTypeWhatsApp:
        return @"WhatsApp";
    case TSECardTypeTwitter:
        return @"Twitter";
    case TSECardTypeInstagram:
        return @"Instagram";
    case TSECardTypeMessenger:
        return @"Messenger";
    case TSECardTypeLINE:
        return @"LINE";
    case TSECardTypeSnapchat:
        return @"Snapchat";
    case TSECardTypeSkype:
        return @"Skype";
    case TSECardTypeLinkedIn:
        return @"LinkedIn";
    default:
        return nil;
    }
}
@end
