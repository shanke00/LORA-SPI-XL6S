#include "bsp_string.h"





char *strrpc(char *str,char *oldstr,char *newstr)
{
	char bstr[64];
	uint8_t i;
	
	memset(bstr,0,sizeof(bstr));

	for(i = 0;i < strlen(str);i++)
	{
    if(!strncmp(str+i,oldstr,strlen(oldstr)))
		{
			strcat(bstr,newstr);
			i += strlen(oldstr) - 1;
    }
		else
		{
			strncat(bstr,str + i,1);
		}
	}
	strcpy(str,bstr);

	return str;
}

void HexToStr(char *pbDest, char *pbSrc, int nLen)
{
  unsigned char ddl,ddh;
  int i;

  for (i=0; i<nLen; i++)
  {
    ddh = 48 + (unsigned char)pbSrc[i] / 16;
    ddl = 48 + (unsigned char)pbSrc[i] % 16;
    if (ddh > 57) ddh = ddh + 7;
    if (ddl > 57) ddl = ddl + 7;
    pbDest[i*2] = ddh;
    pbDest[i*2+1] = ddl;
  }
}












