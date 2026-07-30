#ifndef PSVR_H
#define PSVR_H

/* 
To include function definitions, define PSVR_IMPLEMENTATON before including psvr.h
You should do this in only one c file to prevent duplicate definition */

/* PSVR interfaces in order are
0 - audio 3d
1 - audio control
2 - audio mic
3 - audio chat
4 - hid sensor
5 - hid control
6 - vs h264
7 - vs bulkin
8 - hid control2
*/

/* PSVR box presents 1 device with 9 interfaces
ios presents 9 devices each with 1 interface.
each interface has the correct interface number inside it
so we open each device and leave their handles in this array
*/

#include <gccore.h>

struct psvrdevice {
	s32 devicehandles[9];
	usb_devdesc devicedescriptors[9];
	usb_configurationdesc ucd;
};
extern struct psvrdevice psvrctx;

int PSVR_Open(void);
void PSVR_Close(void);
int PSVR_SendCommandSync(u8 id, u8 * payload, u32 length);
int PSVR_SetPower(u32 on);
int PSVR_EnableVR(void);
int PSVR_DisableVR(void);

#ifdef PSVR_IMPLEMENTATION

struct psvrdevice psvrctx;

int PSVR_Open(void) {
	usb_device_entry devicelist[32];
	memset(devicelist, 0, sizeof(usb_device_entry)*32);
	u8 devcnt = 0;
	if(USB_GetDeviceList(devicelist, 32, 0x00, &devcnt) < 0) { //0x00 return all devic
		return -1;
	}
	/*printf("device count: %d\n", devcnt);
	printf("device entries\n");
	for(int i = 0; i < devcnt; i++) {
		printf("	%02d: %04x, %04x, %04x, %04x\n",
		       i, devicelist[i].device_id, devicelist[i].vid, 
		       devicelist[i].pid, devicelist[i].token);
	}*/


	//ios returns individual interfaces split across many fake devices
	//lets get every device matching vid pid and put it in an array
	//in correct order based on binterfacenum in descriptor
	//and iterate across that as we would iterate across the interfaces
	//of the original device

	for(int d = 0; d < devcnt; d++) {
		s32 fd = 0;
		usb_devdesc udd;

		if(devicelist[d].vid != 0x054c || devicelist[d].pid != 0x09af) //psvr box
			continue;

		if (USB_OpenDevice(devicelist[d].device_id, 0x054c, 0x09af, &fd) < 0) {
			//printf("Couldn't open device %d\n", d);
			return -2;
		}

		USB_GetDescriptors(fd, &udd);
		USB_SetConfiguration(fd, udd.configurations[0].bConfigurationValue);

		int realinum = udd.configurations[0].interfaces[0].bInterfaceNumber;
		
		USB_CloseDevice(&fd);

		//printf("Opening device at index %d into psvrctx device handle array index %d\n", d, realinum);
		
		if (USB_OpenDevice(devicelist[d].device_id, 0x054c, 0x09af, &(psvrctx.devicehandles[realinum])) < 0) {
			printf("Couldn't reopen device %d\n", realinum);
			return -3;
		}
		USB_GetDescriptors(psvrctx.devicehandles[realinum], &(psvrctx.devicedescriptors[realinum]));
		USB_SetConfiguration(psvrctx.devicehandles[realinum], psvrctx.devicedescriptors[realinum].configurations[0].bConfigurationValue);
	}

	return 1;
}

void PSVR_Close(void) {
	//Close all psvr devices
	for(int d = 0; d < 9; d++) {
		if(!psvrctx.devicehandles[d]) continue;
		USB_CloseDevice(&(psvrctx.devicehandles[d]));
		psvrctx.devicehandles[d] = 0;
	}
}

int PSVR_SendCommandSync(u8 id, u8 * payload, u32 length) {
	int ep;

	if(length > 60) return -1;
	
	u8 command[64] ATTRIBUTE_ALIGN(32);
	command[0] = id;   //id
	command[1] = 0x00; //unknown
	command[2] = 0xAA; //magic
	command[3] = length;
	memcpy(&(command[4]), payload, length);

	ep = psvrctx.devicedescriptors[5].configurations[0].interfaces[0].endpoints[1].bEndpointAddress;
	//int numeps = psvrctx.devicedescriptors[5].configurations[0].interfaces[0].bNumEndpoints;
	//printf("im numeps the guy from house my names %d\n", numeps);
	//for(int i = 0; i < numeps; i++) 
	//	if(!(psvrctx.devicedescriptors[5].configurations[0].interfaces[0].endpoints[i].bEndpointAddress & 0x80)) {
	//		ep = psvrctx.devicedescriptors[5].configurations[0].interfaces[0].endpoints[i].bEndpointAddress;
	//		printf("think the right one's %d\n", i);
	//		break;
	//	}
	//printf("%02x, %02x, %02x\n", 
	//psvrctx.devicedescriptors[5].configurations[0].interfaces[0].endpoints[1].bEndpointAddress,
	//psvrctx.devicedescriptors[5].configurations[0].interfaces[0].endpoints[1].bmAttributes,
	//psvrctx.devicedescriptors[5].configurations[0].interfaces[0].endpoints[1].wMaxPacketSize);
	//04, 03, 40

	return USB_WriteIntrMsg(psvrctx.devicehandles[5], ep, length + 4, (void *)command);
}

//these values are endian swapped so watch out

int PSVR_SetPower(u32 on) {
	u8 payload[4] = { (u8)(on), 0, 0, 0 };
	return PSVR_SendCommandSync(0x17, payload, 4);
}

int PSVR_EnableVR(void) {
	u32 payload[2];
	payload[0] = 0x00FFFFFF;
	payload[1] = 0x00000000;
	PSVR_SendCommandSync(0x11, (u8 *)&payload, 8); 
	
	u8 setmode[4] = {0x01, 0x00, 0x00, 0x00};
	PSVR_SendCommandSync(0x23, setmode, 4);
	return 1;
}

//can be used to enable cinematic mode
//use when exiting to fix display
int PSVR_DisableVR(void) { 
	u32 payload[2];
	payload[0] = 0x00FFFFFF;
	payload[1] = 0x00000000;
	PSVR_SendCommandSync(0x11, (u8 *)&payload, 8); 
	
	u8 setmode[4] = {0x00, 0x00, 0x00, 0x00};
	PSVR_SendCommandSync(0x23, setmode, 4);
	return 1;
}

#endif//PSVR_IMPLEMENTATION

#endif//PSVR_H