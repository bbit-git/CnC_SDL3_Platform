/*
 * sdl3_data.h — Game data source discovery and config.
 */
#ifndef SDL3_DATA_H
#define SDL3_DATA_H

void        TD_Data_Load_Config(void);
void        TD_Data_Set_Use_Index(int idx);
void        TD_Data_Set_Legacy_Mode(bool legacy);
void        TD_Data_Set_Android_Path(const char* path); /* Android: override scan root */
void        TD_Setup_Data_Paths(void);
int         TD_Data_List_Sources(void);
void        TD_Print_Help(const char* argv0);

/*
 * Write-path helpers.
 *
 * Returns an absolute path with a trailing '/'.  The directory is created on
 * first call.  The returned pointer is valid for the lifetime of the process.
 *
 * Android : filesDir/saves/   and   filesDir/logs/
 * Linux   : ~/.config/RedOps/saves/ and ~/.config/RedOps/logs/
 */
const char* TD_Get_Save_Path(void);
const char* TD_Get_Log_Path(void);

#endif /* SDL3_DATA_H */
