
/* 测量心率图表数据表 */
CREATE TABLE IF NOT EXISTS TSHeartRateTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址(设备ID) */
    
    startTime           INTEGER,                             /* 开始时间戳 */
    startTimeStr        TEXT,                               /* 开始时间字符串 YYYY-MM-DD HH:MM:SS */
    endTime             INTEGER,                             /* 结束时间戳 */
    duration            INT,                                /* 持续时间 */

    dayStartStr         TEXT,                               /* 日期字符串 YYYY-MM-DD */
    dayStartTime        INTEGER,                             /* 当天0点时间戳 */

    isUserInitiated     BOOL,                               /* 是否是主动测量 */
    valueType           INT,                                /* 数值类型：0普通数据，1最大值，2最小值，3静息心率 */
    value               INT,                                /* 心率数据心率值(次/分钟) */
    UNIQUE(userID, macAddress, startTime, isUserInitiated, valueType)  /* 联合唯一约束 */
);

/* 血氧饱和度数据表 */
CREATE TABLE IF NOT EXISTS TSOxySaturationTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址(设备ID) */

    startTime           INTEGER,                            /* 开始时间戳 */
    startTimeStr        TEXT,                               /* 开始时间字符串 YYYY-MM-DD HH:MM:SS */
    endTime             INTEGER,                            /* 结束时间戳 */
    duration            INT,                                /* 持续时间 */

    dayStartStr         TEXT,                               /* 日期字符串 YYYY-MM-DD */
    dayStartTime        INTEGER,                            /* 当天0点时间戳 */

    isUserInitiated     BOOL,                               /* 是否是主动测量 */
    valueType           INT,                                /* 数值类型：0普通数据，1最大值，2最小值 */
    value               INT,                                /* 血氧饱和度图表数据 */
    UNIQUE(userID, macAddress, startTime, isUserInitiated, valueType)  /* 联合唯一约束 */
);

/* 血压图表数据表 */
CREATE TABLE IF NOT EXISTS TSBloodPressureTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址(设备ID) */

    startTime           INTEGER,                            /* 开始时间戳 */
    startTimeStr        TEXT,                               /* 开始时间字符串 YYYY-MM-DD HH:MM:SS */
    endTime             INTEGER,                            /* 结束时间戳 */
    duration            INT,                                /* 持续时间 */

    dayStartStr         TEXT,                               /* 日期字符串 YYYY-MM-DD */
    dayStartTime        INTEGER,                            /* 当天0点时间戳 */

    isUserInitiated     BOOL,                               /* 是否是主动测量 */
    valueType           INT,                                /* 数值类型：0普通数据，1最大值，2最小值 */
    sbp                 INT,                                /* 收缩压 */
    dbp                 INT,                                /* 舒张压 */
    UNIQUE(userID, macAddress, startTime, isUserInitiated, valueType)  /* 联合唯一约束 */
);

/* 体温数据表 */
CREATE TABLE IF NOT EXISTS TSTemperatureTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址(设备ID) */

    startTime           REAL NOT NULL,                      /* 开始时间戳 */
    startTimeStr        TEXT NOT NULL DEFAULT '',           /* 开始时间字符串 YYYY-MM-DD HH:MM:SS */
    endTime             REAL NOT NULL DEFAULT 0,            /* 结束时间戳 */
    duration            REAL NOT NULL DEFAULT 0,            /* 持续时间(秒) */

    dayStartStr         TEXT NOT NULL DEFAULT '',           /* 日期字符串 YYYY-MM-DD */
    dayStartTime        REAL NOT NULL DEFAULT 0,            /* 当天0点时间戳 */

    isUserInitiated     INTEGER NOT NULL DEFAULT 0,         /* 是否是主动测量 */
    valueType           INTEGER NOT NULL DEFAULT 0,         /* 数值类型：0普通数据，1最大值，2最小值 */
    bodyTemperature     REAL NOT NULL DEFAULT 0,            /* 体温(°C)，0表示无有效数据 */
    wristTemperature    REAL NOT NULL DEFAULT 0,            /* 腕温(°C)，0表示无有效数据 */
    UNIQUE(userID, macAddress, startTime, isUserInitiated, valueType)  /* 联合唯一约束 */
);


/* 压力图表数据表 */
CREATE TABLE IF NOT EXISTS TSHealthStressTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址(设备ID) */

    startTime           INTEGER,                             /* 开始时间戳 */
    startTimeStr        TEXT,                               /* 开始时间字符串 YYYY-MM-DD HH:MM:SS */
    endTime             INTEGER,                            /* 结束时间戳 */
    duration            INT,                                /* 持续时间 */

    dayStartStr         TEXT,                               /* 日期字符串 YYYY-MM-DD */
    dayStartTime        INTEGER,                            /* 当天0点时间戳 */

    isUserInitiated     BOOL,                               /* 是否是主动测量 */
    valueType           INT,                                /* 数值类型：0普通数据，1最大值，2最小值 */
    value               INT,                                /* 压力图表数据 */
    UNIQUE(userID, macAddress, startTime, isUserInitiated, valueType)  /* 联合唯一约束 */
);


/* 心率变异性 (HRV) 明细表 */
CREATE TABLE IF NOT EXISTS TSHeartRateVarTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址(设备ID) */

    startTime           INTEGER,                            /* 开始时间戳 */
    startTimeStr        TEXT,                               /* 开始时间字符串 YYYY-MM-DD HH:MM:SS */
    endTime             INTEGER,                            /* 结束时间戳 */
    duration            INT,                                /* 持续时间(秒) */

    dayStartStr         TEXT,                               /* 日期字符串 YYYY-MM-DD */
    dayStartTime        INTEGER,                            /* 当天0点时间戳 */

    isUserInitiated     BOOL,                               /* 是否是主动测量 */
    valueType           INT,                                /* 数值类型：0普通数据，1最大值，2最小值 */
    value               INT,                                /* HRV 值（毫秒） */
    UNIQUE(userID, macAddress, startTime, isUserInitiated, valueType)  /* 联合唯一约束 */
);

/* 心率变异性 (HRV) 日聚合表（基线 + 状态） */
CREATE TABLE IF NOT EXISTS TSHeartRateVarDailyTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址(设备ID) */

    dayStartTime        INTEGER,                            /* 当天0点时间戳 */
    dayStartStr         TEXT,                               /* 日期字符串 YYYY-MM-DD */

    baseline            INT,                                /* 基线 HRV 值（毫秒），0 表示无 */
    baselineUpper       INT,                                /* 基线上限（毫秒），0 表示无 */
    baselineLower       INT,                                /* 基线下限（毫秒），0 表示无 */

    avgValue            INT,                                /* 当日平均 HRV（毫秒），0 表示无 */
    status              INT,                                /* 当日状态 参考 TSHRVStatus */
    UNIQUE(userID, macAddress, dayStartTime)                /* 每天每设备每用户一行 */
);


/* 睡眠数据表 */
CREATE TABLE IF NOT EXISTS TSSleepTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址(设备ID) */

    startTime           INTEGER,                            /* 开始时间戳 */
    startTimeStr        TEXT,                               /* 开始时间字符串 YYYY-MM-DD HH:MM:SS */
    endTime             INTEGER,                            /* 结束时间戳 */
    duration            INT,                                /* 持续时间(秒)*/

    belongingDate       INTEGER,                             /* 当天0点时间戳 */
    sleepStage          INT,                                 /* 睡眠阶段类型 参考 TSSleepStageType */
    UNIQUE(userID, macAddress, startTime, duration)         /* 联合唯一约束 */
);


/* 每日活动数据表 */
CREATE TABLE IF NOT EXISTS TSDailyExerciseTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址(设备ID) */

    startTime           INTEGER,                            /* 开始时间戳 */
    startTimeStr        TEXT,                               /* 开始时间字符串 YYYY-MM-DD HH:MM:SS */
    endTime             INTEGER,                            /* 结束时间戳 */
    duration            INT,                                /* 持续时间 */

    dayStartStr         TEXT,                               /* 日期字符串 YYYY-MM-DD */
    dayStartTime        INTEGER,                            /* 当天0点时间戳 */

    steps               INT,                                /* 总步数 */
    calories            INT,                                /* 卡路里(小卡) */
    distance            INT,                                /* 距离(米) */

    exercisesDuration   INT,                                /* 运动时长(分钟) */
    exercisesTimes      INT,                                /* 运动次数(次) */
    
    activityDuration    INT,                                /* 活动时长(分钟) */
    activityTimes       INT,                                /* 活动次数(次) */

    UNIQUE(userID, macAddress, startTime)                   /* 联合唯一约束 */
);


/* 运动记录表 */
CREATE TABLE IF NOT EXISTS TSSportRecordTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址(设备ID) */
    sportID             INTEGER NOT NULL,                   /* 运动记录ID(时间戳) */

    startTime           INTEGER,                            /* 开始时间戳 */
    startTimeStr        TEXT,                               /* 开始时间字符串 YYYY-MM-DD HH:MM:SS */
    endTime             INTEGER,                            /* 结束时间戳 */
    duration            INT,                                /* 持续时间 */

    dayStartStr         TEXT,                               /* 日期字符串 YYYY-MM-DD */
    dayStartTime        INTEGER,                            /* 当天0点时间戳 */

    type                INT,                                /* 运动类型 */
    sportMode           INT DEFAULT 0,                      /* 运动模式，参考 TSSportModeEnum */
    steps               INT,                                /* 步数(步) */
    distance            INT,                                /* 距离(米) */
    calorie             INT,                                /* 热量(小卡) */
    
    maxHrValue          INT,                                /* 最大心率 */
    minHrValue          INT,                                /* 最小心率 */
    avgHrValue          INT,                                /* 平均心率 */
    
    minPace             FLOAT,                              /* 最小配速(s/km) */
    maxPace             FLOAT,                              /* 最大配速(s/km) */
    avgPace             FLOAT,                              /* 平均配速(s/km) */

    minCadence          INT,                                /* 最小步频(步/min) */
    maxCadence          INT,                                /* 最大步频(步/min) */
    avgCadence          INT,                                /* 平均步频(步/min) */

    maxSpeed            DOUBLE,                             /* 最大速度(m/h) */
    minSpeed            DOUBLE,                             /* 最小速度(m/h) */
    avgSpeed            DOUBLE,                             /* 平均速度(m/h) */

    warmHrDuration      INT,                                /* 热身心率持续时间(秒) */
    fatBurnHrDuration   INT,                                /* 燃脂心率持续时间(秒) */
    aerobicHrDuration   INT,                                /* 有氧心率持续时间(秒) */
    anaerobicHrDuration INT,                                /* 无氧心率持续时间(秒) */
    extremeHrDuration   INT,                                /* 极限心率持续时间(秒) */
    
    warmHrRatio         INT,                                /* 热身心率比例(%) */
    fatBurnHrRatio      INT,                                /* 燃脂心率比例(%) */
    aerobicHrRatio      INT,                                /* 有氧心率比例(%) */
    anaerobicHrRatio    INT,                                /* 无氧心率比例(%) */
    extremeHrRatio      INT,                                /* 极限心率比例(%) */
    
    displayConfigs      BLOB,                               /* 显示配置位图 */
    UNIQUE(userID, macAddress, sportID)                     /* 联合唯一约束 */
);

/* 运动详情条目表 */
CREATE TABLE IF NOT EXISTS TSSportDetailItemTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址(设备ID) */
    sportID             INTEGER NOT NULL,                   /* 运动记录ID(时间戳) */

    startTime           INTEGER,                            /* 开始时间戳 */
    startTimeStr        TEXT,                               /* 开始时间字符串 YYYY-MM-DD HH:MM:SS */
    endTime             INTEGER,                            /* 结束时间戳 */
    duration            INT,                                /* 持续时间 */

    dayStartStr         TEXT,                               /* 日期字符串 YYYY-MM-DD */
    dayStartTime        INTEGER,                            /* 当天0点时间戳 */

    type                INT,                                /* 运动类型 */
    steps               INT,                                /* 步数 */
    distance            INT,                                /* 距离(m) */
    calorie             INT,                                /* 热量(小卡) */
    pace                INT,                                /* 配速(s/km) */
    cadence             INT,                                /* 步频(步/分钟) */
    speed               DOUBLE,                             /* 速度(m/h) */

    swimStyle           INT,                                /* 泳姿   1: 自由泳 2:蛙泳 3:仰泳 4:蝶泳 */
    swimLaps            INT,                                /* 游泳趟数 */
    swimStrokes         INT,                                /* 游泳划水次数 */
    swimStrokeFreq      INT,                                /* 游泳划水频率 */
    swolf               INT,                                /* 游泳效率 */
    
    jumpCount           INT,                                /* 跳绳-触发次数 */
    jumpBkCount         INT,                                /* 跳绳-中断次数 */
    jumpConsCount       INT,                                /* 跳绳-连续次数 */

    elCount             INT,                                /* 椭圆机-触发次数 */
    elFrequecy          INT,                                /* 椭圆机-触发频率 */
    elMaxFrequecy       INT,                                /* 椭圆机-最大触发频率 */
    elMinFrequecy       INT,                                /* 椭圆机-最小触发频率 */
    
    rowCount            INT,                                /* 划船机-触发次数 */
    rowFrequecy         INT,                                /* 划船机-触发频率 */
    rowMaxFrequecy      INT,                                /* 划船机-最大触发频率 */
    rowMinFrequecy      INT,                                /* 划船机-最小触发频率 */
    UNIQUE(userID, macAddress, sportID, startTime)          /* 联合唯一约束 */
);


/* 运动心率表 */
CREATE TABLE IF NOT EXISTS TSSportHeartRateTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址(设备ID) */
    sportID             INTEGER NOT NULL,                   /* 运动记录ID（时间戳） */

    startTime           INTEGER,                            /* 开始时间戳 */
    startTimeStr        TEXT,                               /* 开始时间字符串 YYYY-MM-DD HH:MM:SS */
    endTime             INTEGER,                            /* 结束时间戳 */
    duration            INT,                                /* 持续时间 */

    dayStartStr         TEXT,                               /* 日期字符串 YYYY-MM-DD */
    dayStartTime        INTEGER,                            /* 当天0点时间戳 */

    value               INT,                                /* 心率值 */
    UNIQUE(userID, macAddress, sportID, startTime)          /* 联合唯一约束 */
);


/* 轨迹表 */
CREATE TABLE IF NOT EXISTS TSSportGPSItemTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址(设备ID) */
    sportID             INTEGER NOT NULL,                   /* 运动记录ID(时间戳) */
    isStartingPoint     INTEGER NOT NULL DEFAULT 0,
    type                INT,                                /* 运动类型 */

    startTime           INTEGER,                            /* 开始时间戳 */
    startTimeStr        TEXT,                               /* 开始时间字符串 YYYY-MM-DD HH:MM:SS */
    endTime             INTEGER,                            /* 结束时间戳 */
    duration            INT,                                /* 持续时间 */

    dayStartStr         TEXT,                               /* 日期字符串 YYYY-MM-DD */
    dayStartTime        INTEGER,                            /* 当天0点时间戳 */
   
    longitude           DOUBLE,                             /* 经度 */
    latitude            DOUBLE,                             /* 纬度 */
    altitude            DOUBLE,                             /* 海拔 */
    satellitesCount     INT,                                /* 卫星数量 */
    UNIQUE(userID, macAddress, sportID, startTime, longitude, latitude, altitude, satellitesCount, isStartingPoint)
);

/* 连接设备存储表 */
CREATE TABLE IF NOT EXISTS TSPeripheralTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    
    bleName             TEXT NOT NULL,                      /* 设备蓝牙名称 */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址 */
    uuidString          TEXT NOT NULL,                      /* 设备UUIDString */
    adData              TEXT,                               /* 广播数据(JSON字符串，业务层按NSDictionary使用) */
    RSSI                INTEGER,                            /* 信号强度(dBm，可能为负数) */
    
    projectId           TEXT NOT NULL,                      /* 设备项目号 */
    firmVersion         TEXT NOT NULL,                      /* 设备固件版本号 */

    isConnected         BOOL,                               /* 绑定类型（1 绑定，0解绑）*/
    connectTime         INTEGER,                            /* 绑定成功时间戳 */
    formatConnectTime   TEXT NOT NULL,                      /* 绑定成功时间 */

    authCode            TEXT,                               /* 绑定随机码(扫码获得，重绑用) */
    brand               TEXT,                               /* 连接时手机品牌 */
    model               TEXT,                               /* 连接时手机型号 */
    systemVersion       TEXT,                               /* 连接时系统版本 */
    autoReconnectIntent BOOL,                               /* 重连意图(1 可自动重连，0 用户主动断开不再自动连) */

    UNIQUE(userID, macAddress )                             /* 联合唯一约束 */
);

/* 连接历史记录存储表 */
CREATE TABLE IF NOT EXISTS TSConnectHistoryTable (
    ID                  INTEGER PRIMARY KEY AUTOINCREMENT,  /* 数据ID */
    userID              TEXT NOT NULL,                      /* 用户ID */
    macAddress          TEXT NOT NULL,                      /* 设备mac地址 */
    
    bleName             TEXT,                                /* 设备蓝牙名称 */
    uuidString          TEXT,                                /* 设备UUIDString */
    projectId           TEXT,                                /* 设备项目号 */
    firmVersion         TEXT,                                /* 设备固件版本号 */
    
    operationType       INT NOT NULL,                       /* 操作类型：1绑定，0解绑，2连接，3断开 */
    operationTime       INTEGER,                            /* 操作时间戳 */
    formatOperationTime TEXT NOT NULL,                      /* 操作时间字符串 */
    operationResult     INT DEFAULT 1,                      /* 操作结果：1成功，0失败 */
    errorMessage        TEXT,                               /* 失败时的错误信息 */
    
    UNIQUE(userID, macAddress, operationTime,operationType) /* 防止重复记录 */
);

-- ========================================
-- 索引设计 - 支持高效查询
-- ========================================

-- 心率表索引
CREATE INDEX IF NOT EXISTS idx_heartrate_raw_time ON TSHeartRateTable(userID, macAddress, startTime);
CREATE INDEX IF NOT EXISTS idx_heartrate_daily ON TSHeartRateTable(userID, macAddress, dayStartStr);

-- 血氧表索引
CREATE INDEX IF NOT EXISTS idx_oxy_raw_time ON TSOxySaturationTable(userID, macAddress, startTime);
CREATE INDEX IF NOT EXISTS idx_oxy_daily ON TSOxySaturationTable(userID, macAddress, dayStartStr);

-- 血压表索引
CREATE INDEX IF NOT EXISTS idx_bp_raw_time ON TSBloodPressureTable(userID, macAddress, startTime);
CREATE INDEX IF NOT EXISTS idx_bp_daily ON TSBloodPressureTable(userID, macAddress, dayStartStr);

-- 压力表索引
CREATE INDEX IF NOT EXISTS idx_stress_raw_time ON TSHealthStressTable(userID, macAddress, startTime);
CREATE INDEX IF NOT EXISTS idx_stress_daily ON TSHealthStressTable(userID, macAddress, dayStartStr);

-- HRV 表索引
CREATE INDEX IF NOT EXISTS idx_hrv_raw_time ON TSHeartRateVarTable(userID, macAddress, startTime);
CREATE INDEX IF NOT EXISTS idx_hrv_daily ON TSHeartRateVarTable(userID, macAddress, dayStartStr);
CREATE INDEX IF NOT EXISTS idx_hrv_daily_dayKey ON TSHeartRateVarDailyTable(userID, macAddress, dayStartTime);

-- 睡眠表索引
CREATE INDEX IF NOT EXISTS idx_sleep_raw_time ON TSSleepTable(userID, macAddress, startTime);
CREATE INDEX IF NOT EXISTS idx_sleep_daily ON TSSleepTable(userID, macAddress, belongingDate);

-- 每日活动表索引
CREATE INDEX IF NOT EXISTS idx_daily_raw_time ON TSDailyExerciseTable(userID, macAddress, startTime);
CREATE INDEX IF NOT EXISTS idx_daily_daily ON TSDailyExerciseTable(userID, macAddress, dayStartStr);

-- 运动记录表索引
CREATE INDEX IF NOT EXISTS idx_sport_raw_time ON TSSportRecordTable(userID, macAddress, startTime);
CREATE INDEX IF NOT EXISTS idx_sport_daily ON TSSportRecordTable(userID, macAddress, dayStartStr);

-- 运动详情表索引
CREATE INDEX IF NOT EXISTS idx_sport_detail_raw_time ON TSSportDetailItemTable(userID, macAddress, startTime);
CREATE INDEX IF NOT EXISTS idx_sport_detail_daily ON TSSportDetailItemTable(userID, macAddress, dayStartStr);

-- 运动心率表索引
CREATE INDEX IF NOT EXISTS idx_sport_hr_raw_time ON TSSportHeartRateTable(userID, macAddress, startTime);
CREATE INDEX IF NOT EXISTS idx_sport_hr_daily ON TSSportHeartRateTable(userID, macAddress, dayStartStr);

-- 轨迹表索引
CREATE INDEX IF NOT EXISTS idx_gps_raw_time ON TSSportGPSItemTable(userID, macAddress, startTime);
CREATE INDEX IF NOT EXISTS idx_gps_daily ON TSSportGPSItemTable(userID, macAddress, dayStartStr);


CREATE TABLE IF NOT EXISTS TSGameRecordTable (
    ID         INTEGER PRIMARY KEY AUTOINCREMENT,
    userID     TEXT NOT NULL,
    macAddress TEXT NOT NULL,
    platform   TEXT NOT NULL,
    startTime  REAL NOT NULL,
    gameType   INTEGER NOT NULL,
    duration   INTEGER NOT NULL,
    score      INTEGER NOT NULL,
    level      INTEGER NOT NULL,
    sourceKey  TEXT NOT NULL,
    UNIQUE (userID, macAddress, platform, startTime, sourceKey)
);
