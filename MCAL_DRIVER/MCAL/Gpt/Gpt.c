#include<MCAL/Gpt/Gpt.h>
#include<MCAL/Gpt/Gpt_Hw.h>
#include<MCAL/Gpt/Gpt_Cfg.h>
#include<MCAL/Gpt/IfxGpt12_reg.h>
#include<MCAL/Dio/Dio.h>

#if (PORT_DEV_ERROR_DETECT == STD_ON)
#define GPT_REPORT_ERROR(ApiId, ErrorId) do { (void)Det_ReportError((uint16)PORT_MODULE_ID, (uint8)PORT_INSTANCE_ID, (uint8)(ApiId), (uint8)(ErrorId)); } while (0)
#else
#define GPT_REPORT_ERROR(ApiId, ErrorId) do { (void)(ApiId); (void)(ErrorId); } while (0)
#endif

static boolean Gpt_Init_Status =FALSE;
static boolean Running= FALSE;
Gpt_ModeType Gpt_CurrentMode =NORMAL_MODE;
//static boolean Stopped= FALSE;
//static boolean Expired= FALSE;

static Gpt_ChannelStateType Gpt_Ch0State = GPT_CHANNEL_INITIALIZED;
static Gpt_ValueType Gpt_Ch0Target;
static Gpt_ValueType Gpt_Ch0StoppedElapsed;
static Gpt_ValueType Gpt_Ch0StoppedRemaining;


static boolean Validate_Config(const Gpt_ConfigType* SelectedConfig);

static boolean Enable_Module(void)
{
   CLC&=~(1U<<DISR);
   if((CLC&(1U<<DISS) )== 0U)
       return TRUE;
  return FALSE;
}

static void Check_Status(volatile unsigned int *REGISTER)
{
    if(*REGISTER &(1U<<T_R)==0U){
          GPT_REPORT_ERROR(GPT_STARTTIMER_ID ,GPT_E_BUSY);
    }else{
       *REGISTER|= (1U<<T_R);
       Running =TRUE;
    }
}

#if (GPT_VERSION_INFO_API == STD_ON)

void Gpt_GetVersionInfo(Std_VersionInfoType *VersionInfoPtr)
{
    if (VersionInfoPtr == NULL_PTR)
    {
        GPT_REPORT_ERROR(GPT_GETVERSIONINFO_ID, GPT_E_PARAM_POINTER);
        return;
    }

    VersionInfoPtr->vendorID = GPT_VENDOR_ID;
    VersionInfoPtr->moduleID = GPT_MODULE_ID;
    VersionInfoPtr->sw_major_version = GPT_SW_MAJOR_VERSION;
    VersionInfoPtr->sw_minor_version = GPT_SW_MINOR_VERSION;
    VersionInfoPtr->sw_patch_version = GPT_SW_PATCH_VERSION;
}

#endif

static boolean Validate_Config(const Gpt_ConfigType* SelectedConfig)
{

    const Gpt_ChannelConfigType *Channel_cfg=NULL_PTR;


        if(SelectedConfig == NULL_PTR || SelectedConfig->NumberOfChannels < 1 || SelectedConfig->NumberOfChannels > GPT_MAX_CHANNELS ||  SelectedConfig -> ChannelConfigPtr == NULL_PTR )
        {
                return FALSE;
        }

        switch(Channel_cfg->GptChannelID)
        {
            case GPT_HW_GPT12_T2:
            case GPT_HW_GPT12_T3:
            case GPT_HW_GPT12_T4:
            case GPT_HW_GPT12_T5:
            case GPT_HW_GPT12_T6:  break;

            default: return FALSE;
        }
        for(uint32 index=0;index< SelectedConfig->NumberOfChannels;index++)
        {
            Channel_cfg = &SelectedConfig->ChannelConfigPtr[index];

            if(Channel_cfg->TickValueMax < 0  || Channel_cfg->TickValueMax > 65535 )
            {
               return FALSE;
            }
            if(Channel_cfg->GptChannelMode!= GPT_CH_MODE_CONTINUOUS && Channel_cfg->GptChannelMode!=   GPT_CH_MODE_ONESHOT)
            {
                return FALSE;
            }


            if(Channel_cfg->InputSelection != GPT_T3_INPUT_NONE && Channel_cfg->InputSelection!= GPT_T3_INPUT_A  && Channel_cfg->InputSelection!= GPT_T3_INPUT_B)
            {
                return FALSE;
            }
        }

    return TRUE;
}

void Gpt_Init(const Gpt_ConfigType* ConfigPtr)
{
    const Gpt_ConfigType *SelectedConfig;
    const Gpt_ChannelConfigType *Channel_cfg;

    SelectedConfig = ConfigPtr;

    if(Validate_Config(SelectedConfig)==FALSE)
    {
       GPT_REPORT_ERROR(GPT_INIT_ID, GPT_E_INIT_FAILED);
        return;
    }
    if(Enable_Module()==FALSE)
    {
        GPT_REPORT_ERROR(GPT_INIT_ID, GPT_E_INIT_FAILED);
        return;
    }

    for(uint32 index=0;index< SelectedConfig->NumberOfChannels;index++)
     {
        Channel_cfg = &SelectedConfig->ChannelConfigPtr[index];
        if(Gpt_Hw_InitChannel(Channel_cfg) != E_OK)
         {
             GPT_REPORT_ERROR(GPT_INIT_ID, GPT_E_INIT_FAILED);
             return;
         }
      }

    Gpt_Init_Status =TRUE;
}

void Gpt_StartTimer(Gpt_ChannelType Channel, Gpt_ValueType Value)
{
    if(Gpt_Init_Status == FALSE)
    {
        GPT_REPORT_ERROR(GPT_STARTTIMER_ID , GPT_E_UNINIT);
        return;
    }

    if(Channel>4)
    {
        GPT_REPORT_ERROR(GPT_STARTTIMER_ID ,GPT_E_PARAM_CHANNEL);
        return;
    }
    if(Value<0 && Value>65535)
    {
        GPT_REPORT_ERROR(GPT_STARTTIMER_ID ,GPT_E_PARAM_VALUE);
    }

    switch(Channel)
    {
    case GPT_HW_GPT12_T2:   Check_Status(&T2CON); break;
    case GPT_HW_GPT12_T3:   Check_Status(&T3CON); break;
    case GPT_HW_GPT12_T4:   Check_Status(&T4CON); break;
    case GPT_HW_GPT12_T5:   Check_Status(&T5CON); break;
    case GPT_HW_GPT12_T6:   Check_Status(&T6CON); break;
    }


}

void Gpt_StopTimer(Gpt_ChannelType Channel)
{
    if(Gpt_Init_Status == FALSE)
    {
        GPT_REPORT_ERROR(GPT_STOPTIMER_ID, GPT_E_UNINIT);
        return;
    }

    if(Channel>4)
    {
        GPT_REPORT_ERROR(GPT_STOPTIMER_ID,GPT_E_PARAM_CHANNEL);
        return;
    }
    switch(Channel)
    {
     case GPT_HW_GPT12_T2:  if(( T2CON &(1U<<6))!=0)   T2CON |= (0U<<6);  break;
     case GPT_HW_GPT12_T3:  if(( T3CON &(1U<<6))!=0)   T3CON |= (0U<<6);  break;
     case GPT_HW_GPT12_T4:  if(( T4CON &(1U<<6))!=0)   T4CON |= (0U<<6);  break;
     case GPT_HW_GPT12_T5:  if(( T5CON &(1U<<6))!=0)   T5CON |= (0U<<6);  break;
     case GPT_HW_GPT12_T6:  if(( T6CON &(1U<<6))!=0)   T6CON |= (0U<<6);  break;

    }


}

void Gpt_EnableNotification(Gpt_ChannelType Channel)
{
    if( Gpt_Init_Status!=TRUE)
    {
          GPT_REPORT_ERROR(GPT_ENABLENOTIFICATION_ID  , GPT_E_UNINIT);
          return;
    }

    if(Channel>4)
    {
            GPT_REPORT_ERROR(GPT_ENABLENOTIFICATION_ID ,GPT_E_PARAM_CHANNEL);
            return;
    }
    const Gpt_ConfigType *SelectedConfig =&Gpt_Config;
    const Gpt_ChannelConfigType *Channel_cfg = NULL_PTR;

    for(uint32 index=0;index<SelectedConfig->NumberOfChannels;index++)
     {
           Channel_cfg= &SelectedConfig->ChannelConfigPtr[index];
     }

}

void Gpt_DisableNotification(Gpt_ChannelType Channel)
{
    if( Gpt_Init_Status!=TRUE)
    {
      GPT_REPORT_ERROR(GPT_ENABLENOTIFICATION_ID  , GPT_E_UNINIT);
      return;
    }
    if(Channel>4)
    {
      GPT_REPORT_ERROR(GPT_ENABLENOTIFICATION_ID ,GPT_E_PARAM_CHANNEL);
      return;
    }

}

void Gpt_EnableWakeup(Gpt_ChannelType Channel)
{
    if( Gpt_Init_Status!=TRUE)
    {
          GPT_REPORT_ERROR(GPT_ENABLEWAKEUP_ID , GPT_E_UNINIT);
          return;
    }
    if(Channel>4)
    {
        GPT_REPORT_ERROR(GPT_ENABLEWAKEUP_ID , GPT_E_PARAM_CHANNEL);
          return;
    }
    const Gpt_ConfigType *SelectedConfig=&Gpt_Config;
    const Gpt_ChannelConfigType *Channel_Config=NULL_PTR;
      for(uint32 index=0;index<SelectedConfig->NumberOfChannels;index++)
      {
          Channel_Config= &SelectedConfig->ChannelConfigPtr[index];
          if(Channel_Config->GptChannelID == Channel && Channel_Config->EnableWakeup == TRUE)
          {

          }
      }
}

#if (GPT_REPORT_WAKEUP_SOURCE == STD_ON) &&  (GPT_WAKEUP_FUNCTIONALITY_API == STD_ON)

void Gpt_SetMode(Gpt_ModeType Mode)
{
    const Gpt_ChannelConfigType *channelConfig;
    boolean notificationEnabled;

    if (Gpt_Init_Status != TRUE)
    {
        GPT_REPORT_ERROR(GPT_SETMODE_ID, GPT_E_UNINIT);
        return;
    }

    if ((Mode != SLEEP_MODE) && (Mode != NORMAL_MODE))
    {
        GPT_REPORT_ERROR(GPT_SETMODE_ID, GPT_E_PARAM_MODE);
        return;
    }

    /* This build always initializes the single channel in Gpt_Config. */
    channelConfig = &Gpt_Config.ChannelConfigPtr[0];

    if (Mode == SLEEP_MODE)
    {
        Gpt_Hw_SetT3NotificationRequest(FALSE);

        if (Gpt_Ch0State == GPT_CHANNEL_RUNNING)
        {
            Gpt_StopTimer(channelConfig->GptChannelID);
        }

        Gpt_CurrentMode = SLEEP_MODE;
    }
    else
    {
        notificationEnabled = (channelConfig->GptNotification != NULL_PTR) &&(Gpt_Ch0NotificationEnabled == TRUE);

        Gpt_CurrentMode = NORMAL_MODE;
        Gpt_Hw_SetT3NotificationRequest(notificationEnabled);
    }
}

#endif

static Gpt_ValueType Gpt_GetChannelTime(Gpt_ChannelType Channel, boolean RemainingTime)
{
    Gpt_ValueType target;
    Gpt_ValueType preload;
    Gpt_ValueType elapsed;


     switch(Gpt_Ch0State)
     {
            case GPT_CHANNEL_RUNNING: target = Gpt_Ch0Target;
                                      preload = (Gpt_ValueType) (65536U- target);
                                      elapsed = Gpt_Hw_GetT3Value() - preload;
                                      return (RemainingTime == TRUE) ? (target - elapsed) : elapsed;

            case GPT_CHANNEL_STOPPED:  return (RemainingTime == TRUE) ? Gpt_Ch0StoppedRemaining : Gpt_Ch0StoppedElapsed;

            case GPT_CHANNEL_INITIALIZED:

            default:
                          return 0U;

      }

}
Gpt_ValueType Gpt_GetTimeElapsed(Gpt_ChannelType Channel)
{
    const Gpt_ConfigType *SelectedConfig=&Gpt_Config;
    if( Gpt_Init_Status!=TRUE)
    {
        GPT_REPORT_ERROR(GPT_GET_TIME_ELAPSED_ID , GPT_E_UNINIT);
        return 0;
    }
    if (Channel != SelectedConfig->ChannelConfigPtr[0].GptChannelID)
    {
        GPT_REPORT_ERROR(GPT_GET_TIME_ELAPSED_ID, GPT_E_PARAM_CHANNEL);
        return 0U;
    }


    return Gpt_GetChannelTime( Channel, FALSE);
}


Gpt_ValueType Gpt_GetTimeRemaining(Gpt_ChannelType Channel)
{
    const Gpt_ConfigType *SelectedConfig=&Gpt_Config;
    if( Gpt_Init_Status!=TRUE)
    {
       GPT_REPORT_ERROR(GPT_GETTIMEREMAINING_ID   , GPT_E_UNINIT);
       return 0;
    }
    if (Channel != SelectedConfig->ChannelConfigPtr[0].GptChannelID)
    {
        GPT_REPORT_ERROR(GPT_GETTIMEREMAINING_ID, GPT_E_PARAM_CHANNEL);
        return 0U;
    }

    return Gpt_GetChannelTime( Channel, TRUE);
}

#if (GPT_DEINIT_API == STD_ON)

void Gpt_DeInit(void)
{
    if (Gpt_Init_Status != TRUE)
    {
        GPT_REPORT_ERROR(GPT_DEINIT_ID, GPT_E_UNINIT);
        return;
    }

    if (Gpt_Ch0State == GPT_CHANNEL_RUNNING)
    {
        (void)Det_ReportRuntimeError(GPT_MODULE_ID, GPT_INSTANCE_ID,
                                     GPT_DEINIT_ID, GPT_E_BUSY);
        return;
    }

    Gpt_Hw_DeInitT3();

    Gpt_Ch0State = GPT_CHANNEL_INITIALIZED;
    Gpt_Ch0Target = 0U;
    Gpt_Ch0StoppedElapsed = 0U;
    Gpt_Ch0StoppedRemaining = 0U;
    Gpt_Init_Status = FALSE;
}

#endif

#if (GPT_REPORT_WAKEUP_SOURCE == STD_ON) &&  (GPT_WAKEUP_FUNCTIONALITY_API == STD_ON)

void Gpt_DisableWakeup(Gpt_ChannelType Channel)
{
    (void)Channel;

    if (Gpt_Init_Status != TRUE)
    {
        GPT_REPORT_ERROR(GPT_DISABLEWAKEUP_ID, GPT_E_UNINIT);
        return;
    }

    /* This configuration has no wakeup-capable channel. */
    GPT_REPORT_ERROR(GPT_DISABLEWAKEUP_ID, GPT_E_PARAM_CHANNEL);
}

void Gpt_CheckWakeup(EcuM_WakeupSourceType WakeupSource)
{
    (void)WakeupSource;

    if (Gpt_Init_Status != TRUE)
    {
        GPT_REPORT_ERROR(GPT_CHECKWAKEUP_ID, GPT_E_UNINIT);
    }
}

#endif

Std_ReturnType Gpt_GetPredefTimerValue(Gpt_PredefTimerType PredefTimer, uint32 *TimerValuePtr)
{
    (void)PredefTimer;

    if (Gpt_Init_Status != TRUE)
    {
        GPT_REPORT_ERROR(GPT_GETPREDEFTIMERVALUE_ID, GPT_E_UNINIT);
        return E_NOT_OK;
    }

    if (Gpt_CurrentMode == SLEEP_MODE)
    {
        GPT_REPORT_ERROR(GPT_GETPREDEFTIMERVALUE_ID, GPT_E_MODE);
        return E_NOT_OK;
    }

    if (TimerValuePtr == NULL_PTR)
    {
        GPT_REPORT_ERROR(GPT_GETPREDEFTIMERVALUE_ID, GPT_E_PARAM_POINTER);
        return E_NOT_OK;
    }

    GPT_REPORT_ERROR(GPT_GETPREDEFTIMERVALUE_ID, GPT_E_PARAM_PREDEF_TIMER);
    return E_NOT_OK;
}




