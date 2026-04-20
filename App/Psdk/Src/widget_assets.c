#include "widget_assets.h"

#include "widget_file_c/cn_big_screen/widget_config_json.h"
#include "widget_file_c/en_big_screen/widget_config_json.h"

static T_DjiWidgetFileBinaryArray s_ytWidgetCnFiles[] = {
    {
        .fileName = "widget_config.json",
        .fileSize = (uint32_t) (sizeof(widget_file_c_cn_big_screen_widget_config_json) - 1U),
        .fileBinaryArray = widget_file_c_cn_big_screen_widget_config_json
    }
};

static T_DjiWidgetFileBinaryArray s_ytWidgetEnFiles[] = {
    {
        .fileName = "widget_config.json",
        .fileSize = (uint32_t) (sizeof(widget_file_c_en_big_screen_widget_config_json) - 1U),
        .fileBinaryArray = widget_file_c_en_big_screen_widget_config_json
    }
};

static const T_DjiWidgetBinaryArrayConfig s_ytWidgetCnConfig = {
    .binaryArrayCount = 1U,
    .fileBinaryArrayList = s_ytWidgetCnFiles
};

static const T_DjiWidgetBinaryArrayConfig s_ytWidgetEnConfig = {
    .binaryArrayCount = 1U,
    .fileBinaryArrayList = s_ytWidgetEnFiles
};

const T_DjiWidgetBinaryArrayConfig *WidgetAssets_GetChineseConfig(void)
{
    return &s_ytWidgetCnConfig;
}

const T_DjiWidgetBinaryArrayConfig *WidgetAssets_GetEnglishConfig(void)
{
    return &s_ytWidgetEnConfig;
}
