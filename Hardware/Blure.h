#ifndef __BLURE_H
#define __BLURE_H

void blure_clear(void);
_Bool blure_wait_recive(void);
_Bool blure_send_cmd(char *cmd,char *res);	
_Bool blure_send_data(char *res,char *fmt,...);


#endif

