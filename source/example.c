#include <stdio.h>
#include <stdlib.h>
#include <gccore.h>
#include <string.h>
#include <wiiuse/wpad.h>
#include <wiikeyboard/keyboard.h>
#define PSVR_IMPLEMENTATION
#include "psvr.h"
#include <malloc.h>

static void *xfb = NULL;
static GXRModeObj *rmode = NULL;
int pleaseexit = 0;

void poop(uint a, void * b) {
	pleaseexit = 1;
}

void boobs(void) {
	pleaseexit = 1;
}

int main(int argc, char **argv) {
	int lala = IOS_ReloadIOS(58);

	VIDEO_Init();
	WPAD_Init();

	SYS_SetPowerCallback(boobs);
	SYS_SetResetCallback(poop);

	//rmode = &TVPal528Prog;
	rmode = VIDEO_GetPreferredMode(NULL);
	rmode->viWidth = 720;
	rmode->fbWidth = 720;
	rmode->viXOrigin = 0;
	rmode->viYOrigin = 0;
	//rmode->xfbHeight = 576;

	xfb = MEM_K0_TO_K1(memalign(32, 720*576*2));
	//console_init(xfb,4,0,rmode->fbWidth,rmode->xfbHeight,rmode->fbWidth*VI_DISPLAY_PIX_SZ);
	CON_EnableGecko(1, 0);
	VIDEO_Configure(rmode);
	VIDEO_SetNextFramebuffer(xfb);
	VIDEO_SetBlack(false);
	VIDEO_Flush();

	VIDEO_WaitVSync();
	if(rmode->viTVMode&VI_NON_INTERLACE) VIDEO_WaitVSync();
	
	for(int y = 0; y < 576; y++)
		for(int x = 0; x < 360; x++)
			((u32 *)xfb)[(y*360)+x] = (x > 180) ? COLOR_PURPLE : COLOR_SKYBLUE;

	printf("\033[2J");
	printf("\x1b[2;0H");
	printf("Hello World!\n");
	printf("ios reload return %d\n", lala);
	printf("USB_Initialize(): %d\n", USB_Initialize());

	//Should wait a moment between usb init and trying to open psvr. ~3 seconds
	for(int i = 0; i < 180; i++) VIDEO_WaitVSync();

	PSVR_Open();

	for(int i = 0; i < 10; i++) VIDEO_WaitVSync();

	//You can automatically enable power on headset if you like
	if(!PSVR_SetPower(1)) printf("Set power on fail\n");

	while(1) {
	//for(int i = 0; i < 1; i++) {
		//printf("\033[2J");
		printf("\x1b[0;0H");

		WPAD_ScanPads();
		u32 pressed = WPAD_ButtonsDown(0);
		if ( pressed & WPAD_BUTTON_HOME ) pleaseexit++;
		if(pleaseexit) break;

		//Do these every frame because idk the thing might forget
		//Enablevr will try to set the headset into vr mode
		PSVR_EnableVR();
		//Disablevr tries to put it into cinematic mode
		//Cinematic mode wroks fine
		//except i havent added the things that let you change the settings
		//PSVR_DisableVR();

		for(int i = 0; i < 2; i++) VIDEO_WaitVSync();
	}
	
	//Disablevr also makes the tv mirror work so use when exiting
	PSVR_DisableVR();
	//switch off headset to be polite
	PSVR_SetPower(0);
	PSVR_Close();

	return 0;
}
