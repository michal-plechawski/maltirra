//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2015 Avery Lee
//
//	This program is free software; you can redistribute it and/or modify
//	it under the terms of the GNU General Public License as published by
//	the Free Software Foundation; either version 2 of the License, or
//	(at your option) any later version.
//
//	This program is distributed in the hope that it will be useful,
//	but WITHOUT ANY WARRANTY; without even the implied warranty of
//	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//	GNU General Public License for more details.
//
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <devicecatalog.h>
#include <devicemanager.h>
#include <at/atcore/device.h>
#include <at/atdevices/devices.h>
#include <iterator>
#include <vector>

extern const ATDeviceDefinition g_ATDeviceDefModem;
extern const ATDeviceDefinition g_ATDeviceDefBlackBox;
extern const ATDeviceDefinition g_ATDeviceDefBlackBoxFloppy;
extern const ATDeviceDefinition g_ATDeviceDefMIO;
extern const ATDeviceDefinition g_ATDeviceDefHardDisks;
extern const ATDeviceDefinition g_ATDeviceDefIDEPhysDisk;
extern const ATDeviceDefinition g_ATDeviceDefIDERawImage;
extern const ATDeviceDefinition g_ATDeviceDefIDEVHDImage;
extern const ATDeviceDefinition g_ATDeviceDefRTime8;
extern const ATDeviceDefinition g_ATDeviceDefCovox;
extern const ATDeviceDefinition g_ATDeviceDefXEP80;
extern const ATDeviceDefinition g_ATDeviceDefSlightSID;
extern const ATDeviceDefinition g_ATDeviceDefDragonCart;
extern const ATDeviceDefinition g_ATDeviceDefSIOClock;
extern const ATDeviceDefinition g_ATDeviceDefTestSIOPoll3;
extern const ATDeviceDefinition g_ATDeviceDefTestSIOPoll4;
extern const ATDeviceDefinition g_ATDeviceDefTestSIOHighSpeed;
extern const ATDeviceDefinition g_ATDeviceDefPCLink;
extern const ATDeviceDefinition g_ATDeviceDefHostDevice;
extern const ATDeviceDefinition g_ATDeviceDefPrinter;
extern const ATDeviceDefinition g_ATDeviceDef850;
extern const ATDeviceDefinition g_ATDeviceDef835Modem;
extern const ATDeviceDefinition g_ATDeviceDef1030Modem;
extern const ATDeviceDefinition g_ATDeviceDefXM301Modem;
extern const ATDeviceDefinition g_ATDeviceDefSX212;
extern const ATDeviceDefinition g_ATDeviceDefMidiMate;
extern const ATDeviceDefinition g_ATDeviceDefSDrive;
extern const ATDeviceDefinition g_ATDeviceDefSIO2SD;
extern const ATDeviceDefinition g_ATDeviceDefVeronica;
extern const ATDeviceDefinition g_ATDeviceDefRVerter;
extern const ATDeviceDefinition g_ATDeviceDefSoundBoard;
extern const ATDeviceDefinition g_ATDeviceDefPocketModem;
extern const ATDeviceDefinition g_ATDeviceDefKMKJZIDE;
extern const ATDeviceDefinition g_ATDeviceDefKMKJZIDE2;
extern const ATDeviceDefinition g_ATDeviceDefMyIDED1xx;
extern const ATDeviceDefinition g_ATDeviceDefMyIDED5xx;
extern const ATDeviceDefinition g_ATDeviceDefMyIDE2;
extern const ATDeviceDefinition g_ATDeviceDefSIDE;
extern const ATDeviceDefinition g_ATDeviceDefSIDE2;
extern const ATDeviceDefinition g_ATDeviceDefSIDE3;
extern const ATDeviceDefinition g_ATDeviceDefDongle;
extern const ATDeviceDefinition g_ATDeviceDefPBIDisk;
extern const ATDeviceDefinition g_ATDeviceDefDiskDrive810;
extern const ATDeviceDefinition g_ATDeviceDefDiskDrive810Archiver;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveHappy810;
extern const ATDeviceDefinition g_ATDeviceDefDiskDrive1050;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveUSDoubler;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveSpeedy1050;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveSpeedyXF;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveHappy1050;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveSuperArchiver;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveSuperArchiverBW;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveTOMS1050;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveTygrys1050;
extern const ATDeviceDefinition g_ATDeviceDefDiskDrive1050Duplicator;
extern const ATDeviceDefinition g_ATDeviceDefDiskDrive1050Turbo;
extern const ATDeviceDefinition g_ATDeviceDefDiskDrive1050TurboII;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveISPlate;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveIndusGT;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveXF551;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveATR8000;
extern const ATDeviceDefinition g_ATDeviceDefDiskDrivePercomRFD;
extern const ATDeviceDefinition g_ATDeviceDefDiskDrivePercomAT;
extern const ATDeviceDefinition g_ATDeviceDefDiskDrivePercomATSPD;
extern const ATDeviceDefinition g_ATDeviceDefDiskDrive810Turbo;
extern const ATDeviceDefinition g_ATDeviceDefDiskDriveAMDC;
extern const ATDeviceDefinition g_ATDeviceDefDiskDrive815;
extern const ATDeviceDefinition g_ATDeviceDefBrowser;
extern const ATDeviceDefinition g_ATDeviceDefVBXE;
extern const ATDeviceDefinition g_ATDeviceDefXELCF;
extern const ATDeviceDefinition g_ATDeviceDefXELCF3;
extern const ATDeviceDefinition g_ATDeviceDefRapidus;
extern const ATDeviceDefinition g_ATDeviceDefWarpOS;
extern const ATDeviceDefinition g_ATDeviceDefCustom;
extern const ATDeviceDefinition g_ATDeviceDefBlockDevVFAT16;
extern const ATDeviceDefinition g_ATDeviceDefBlockDevVFAT32;
extern const ATDeviceDefinition g_ATDeviceDefBlockDevVSDFS;
extern const ATDeviceDefinition g_ATDeviceDefBlockDevTemporaryWriteFilter;
extern const ATDeviceDefinition g_ATDeviceDef1090;
extern const ATDeviceDefinition g_ATDeviceDefBit3FullView;
extern const ATDeviceDefinition g_ATDeviceDefComputerEyes;
extern const ATDeviceDefinition g_ATDeviceDefVideoGenerator;
extern const ATDeviceDefinition g_ATDeviceDefVideoStillImage;
extern const ATDeviceDefinition g_ATDeviceDefSimCovox;
extern const ATDeviceDefinition g_ATDeviceDef1400XL;
extern const ATDeviceDefinition g_ATDeviceDef1450XLDiskController;
extern const ATDeviceDefinition g_ATDeviceDef1450XLDiskControllerFull;
extern const ATDeviceDefinition g_ATDeviceDef1450XLTONGDiskControllerFull;
extern const ATDeviceDefinition g_ATDeviceDef1030Full;
extern const ATDeviceDefinition g_ATDeviceDef835Full;
extern const ATDeviceDefinition g_ATDeviceDefSIOSerialAdapter;
extern const ATDeviceDefinition g_ATDeviceDefMPP1000E;
extern const ATDeviceDefinition g_ATDeviceDefPrinter820;
extern const ATDeviceDefinition g_ATDeviceDefPrinter820Full;
extern const ATDeviceDefinition g_ATDeviceDefPrinter1025;
extern const ATDeviceDefinition g_ATDeviceDefPrinter1025Full;
extern const ATDeviceDefinition g_ATDeviceDefPrinter1029;
extern const ATDeviceDefinition g_ATDeviceDefPrinter1029Full;
extern const ATDeviceDefinition g_ATDeviceDefPrinter825;
extern const ATDeviceDefinition g_ATDeviceDefPrinter1020;
extern const ATDeviceDefinition g_ATDeviceDef850Full;
extern const ATDeviceDefinition g_ATDeviceDefThePill;
extern const ATDeviceDefinition g_ATDeviceDefMultiplexer;
extern const ATDeviceDefinition g_ATDeviceDefPipeSerial;

namespace {
static constexpr const ATDeviceDefinition *kCoreDefinitions[]={
	&g_ATDeviceDefModem,
	&g_ATDeviceDefBlackBox,
	&g_ATDeviceDefBlackBoxFloppy,
	&g_ATDeviceDefMIO,
	&g_ATDeviceDefHardDisks,
	&g_ATDeviceDefIDEPhysDisk,
	&g_ATDeviceDefIDERawImage,
	&g_ATDeviceDefIDEVHDImage,
	&g_ATDeviceDefRTime8,
	&g_ATDeviceDefCovox,
	&g_ATDeviceDefXEP80,
	&g_ATDeviceDefSlightSID,
	&g_ATDeviceDefDragonCart,
	&g_ATDeviceDefSIOClock,
	&g_ATDeviceDefTestSIOPoll3,
	&g_ATDeviceDefTestSIOPoll4,
	&g_ATDeviceDefTestSIOHighSpeed,
	&g_ATDeviceDefPCLink,
	&g_ATDeviceDefHostDevice,
	&g_ATDeviceDefPrinter,
	&g_ATDeviceDef850,
	&g_ATDeviceDef850Full,
	&g_ATDeviceDef835Modem,
	&g_ATDeviceDef1030Modem,
	&g_ATDeviceDefXM301Modem,
	&g_ATDeviceDefSX212,
	&g_ATDeviceDefMidiMate,
	&g_ATDeviceDefSDrive,
	&g_ATDeviceDefSIO2SD,
	&g_ATDeviceDefVeronica,
	&g_ATDeviceDefRVerter,
	&g_ATDeviceDefSoundBoard,
	&g_ATDeviceDefPocketModem,
	&g_ATDeviceDefKMKJZIDE,
	&g_ATDeviceDefKMKJZIDE2,
	&g_ATDeviceDefMyIDED1xx,
	&g_ATDeviceDefMyIDED5xx,
	&g_ATDeviceDefMyIDE2,
	&g_ATDeviceDefSIDE,
	&g_ATDeviceDefSIDE2,
	&g_ATDeviceDefSIDE3,
	&g_ATDeviceDefDongle,
	&g_ATDeviceDefPBIDisk,
	&g_ATDeviceDefDiskDrive810,
	&g_ATDeviceDefDiskDrive810Archiver,
	&g_ATDeviceDefDiskDriveHappy810,
	&g_ATDeviceDefDiskDrive1050,
	&g_ATDeviceDefDiskDriveUSDoubler,
	&g_ATDeviceDefDiskDriveSpeedy1050,
	&g_ATDeviceDefDiskDriveSpeedyXF,
	&g_ATDeviceDefDiskDriveHappy1050,
	&g_ATDeviceDefDiskDriveSuperArchiver,
	&g_ATDeviceDefDiskDriveSuperArchiverBW,
	&g_ATDeviceDefDiskDriveTOMS1050,
	&g_ATDeviceDefDiskDriveTygrys1050,
	&g_ATDeviceDefDiskDrive1050Duplicator,
	&g_ATDeviceDefDiskDrive1050Turbo,
	&g_ATDeviceDefDiskDrive1050TurboII,
	&g_ATDeviceDefDiskDriveISPlate,
	&g_ATDeviceDefDiskDriveIndusGT,
	&g_ATDeviceDefDiskDriveXF551,
	&g_ATDeviceDefDiskDriveATR8000,
	&g_ATDeviceDefDiskDrivePercomRFD,
	&g_ATDeviceDefDiskDrivePercomAT,
	&g_ATDeviceDefDiskDrivePercomATSPD,
	&g_ATDeviceDefDiskDrive810Turbo,
	&g_ATDeviceDefDiskDriveAMDC,
	&g_ATDeviceDefDiskDrive815,
	&g_ATDeviceDefBrowser,
	&g_ATDeviceDefVBXE,
	&g_ATDeviceDefXELCF,
	&g_ATDeviceDefXELCF3,
	&g_ATDeviceDefRapidus,
	&g_ATDeviceDefWarpOS,
	&g_ATDeviceDefCustom,
	&g_ATDeviceDefBlockDevVFAT16,
	&g_ATDeviceDefBlockDevVFAT32,
	&g_ATDeviceDefBlockDevVSDFS,
	&g_ATDeviceDefBlockDevTemporaryWriteFilter,
	&g_ATDeviceDef1090,
	&g_ATDeviceDefBit3FullView,
	&g_ATDeviceDefComputerEyes,
	&g_ATDeviceDefVideoGenerator,
	&g_ATDeviceDefVideoStillImage,
	&g_ATDeviceDefSimCovox,
	&g_ATDeviceDef1400XL,
	&g_ATDeviceDef1450XLDiskController,
	&g_ATDeviceDef1450XLDiskControllerFull,
	&g_ATDeviceDef1450XLTONGDiskControllerFull,
	&g_ATDeviceDef1030Full,
	&g_ATDeviceDef835Full,
	&g_ATDeviceDefSIOSerialAdapter,
	&g_ATDeviceDefMPP1000E,
	&g_ATDeviceDefPrinter820,
	&g_ATDeviceDefPrinter820Full,
	&g_ATDeviceDefPrinter1025,
	&g_ATDeviceDefPrinter1025Full,
	&g_ATDeviceDefPrinter1029,
	&g_ATDeviceDefPrinter1029Full,
	&g_ATDeviceDefPrinter825,
	&g_ATDeviceDefPrinter1020,
	&g_ATDeviceDefThePill,
	&g_ATDeviceDefMultiplexer,
	&g_ATDeviceDefPipeSerial,
};

const ATDeviceCatalogCategory kCategories[]={
	{
		L"Parallel Bus Interface (PBI) devices",
		"pbi",
		{
			{
				"1090",
				L"1090 80 Column Video Card",
				L"PBI-based 80 column video display card for the 1090 XL expansion system."
			},
			{
				"blackbox",
				L"Black Box",
				L"The CSS Black Box attaches to the PBI port to provide SCSI hard disk, RAM disk, "
					L"parallel printer port, and RS-232 serial port functionality.\n"
					L"The built-in firmware is configured by pressing the Black Box's Menu button."
			},
			{
				"kmkjzide",
				L"KMK/J\u017B IDE v1",
				L"A PBI-based hard disk interface for parallel ATA hard disk devices.",
			},
			{
				"kmkjzide2",
				L"KMK/J\u017B IDE v2 (IDEPlus 2.0)",
				L"A PBI-based hard disk interface for parallel ATA hard disk devices. Version 2 "
					L"adds expanded firmware and built-in SpartaDOS X capability."
			},
			{
				"mio", L"MIO",
				L"The ICD Multi-I/O (MIO) is a PBI device that adds SCSI hard disk, RAM disk, "
					L"parallel printer port, and RS-232 serial port functionality.\n"
					L"The MIO firmware's built-in menu is accessed with Select+Reset."
			},
		},
	},
	{
		L"Cartridge devices",
		"cartridge",
		{
			{ "dragoncart", L"DragonCart",
				L"Adds an Ethernet port to the computer. No firmware is built-in; "
					L"networking software must be run separately."
			},
			{ "multiplexer", L"Multiplexer",
				L"Cartridge device made by Computer Software Services (CSS) that allows computers to share disk drives and printers over a local network.\n"
				L"At least two emulated computers are needed each with a Multiplexer, one running the MASTER.COM software to share its devices and the rest "
				L"running the MUX OS or equivalent to access those devices over the network.\n"
				L"This emulation simulates the parallel ribbon cable bus with a shared TCP/IP port."
			},
			{ "myide-d5xx", L"MyIDE (cartridge)",
				L"IDE adapter attached to cartridge port, using the $D5xx address range."
			},
			{ "myide2", L"MyIDE-II",
				L"Enhanced version of the MyIDE interface, providing a CompactFlash interface with "
					L"hot-swap support and banked flash memory with three access windows."
			},
			{ "rtime8", L"R-Time 8",
				L"A simple cartridge that provides a real-time clock. It was specifically designed "
					L"to work in the pass-through port of the SpartaDOS X cartridge. Separate software "
					L"is required to provide the Z: device handler."
			},
			{ "side", L"SIDE",
				L"Cartridge with 512K of flash and a CompactFlash port for storage."
			},
			{ "side2", L"SIDE 2",
				L"Enhanced version of SIDE with enhanced banking, CompactFlash change detection support, "
					L"and improved Ultimate1MB compatibility."
			},
			{ "side3", L"SIDE 3",
				L"Third-generation SIDE device with SD card storage, cartridge emulation, and DMA support."
			},
			{ "slightsid", L"SlightSID",
				L"A cartridge-shaped adapter for the C64's SID sound chip."
			},
			{ "veronica", L"Veronica",
				L"A cartridge-based 65C816 coprocessor with 128K of on-board memory.\n"
					L"Veronica does not have on-board firmware, so software must be externally loaded to use it."
			},
			{ "thepill", L"The Pill",
				L"A cartridge from Computer Software Services which has no ROM of its own, but has a switch to write protect the cartridge memory areas to allow RAM to simulate a cartridge. Requires at least 48K of memory."
			},
		}
	},
	{
		L"Internal devices",
		"internal",
		{
			{ "1450xldisk", L"1450XLD Disk Controller",
				L"Internal PBI-based disk controller in the 1450XLD."
			},
			{ "1450xldiskfull", L"1450XLD Disk Controller (full emulation)",
				L"Internal PBI-based disk controller in the 1450XLD, with full 8040 controller emulation."
			},
			{ "1450xltongdiskfull", L"1450XLD \"TONG\" Disk Controller (full emulation)",
				L"Internal PBI-based disk controller in the \"TONG\" integrated version of the 1450XLD, with full 8040 controller emulation."
			},
			{ "warpos", L"APE Warp+ OS 32-in-1",
				L"Internal upgrade allowing for soft-switching between 32 different OS ROMs in an XL/XE system."
			},
			{ "bit3", L"Bit 3 Full-View 80",
				L"Add-on 80 column video board for the 800 that replaces RAM slot 3."
			},
			{ "covox", L"Covox",
				L"Provides a simple DAC for 8-bit digital sound."
			},
			{ "rapidus", L"Rapidus Accelerator",
				L"Switchable 6502/65C816 based accelerator running at 20MHz with 15MB of memory and 512KB of flash."
			},
			{ "soundboard", L"SoundBoard",
				L"Provides multi-channel, wavetable sound capabilities with 512K of internal memory."
			},
			{ "myide-d1xx", L"MyIDE (internal)",
				L"IDE adapter attached to internal port, using the $D1xx address range."
			},
			{ "vbxe", L"VideoBoard XE (VBXE)",
				L"Adds an enhanced video display adapter with 512K of video RAM, 640x horizontal resolution, 8-bit overlays, attribute map, and blitter.\n"
				L"VBXE requires special software to use enhanced features. This software is not included with the emulator."
			},
			{ "xelcf", L"XEL-CF CompactFlash Adapter",
				L"CompactFlash adapter attached to internal port, using the $D1xx address range. Includes reset strobe."
			},
			{ "xelcf3", L"XEL-CF3 CompactFlash Adapter",
				L"CompactFlash adapter attached to internal port, using the $D1xx address range. Includes reset strobe and swap button."
			},
		}
	},
	{
		L"Controller port devices",
		"joyport",
		{
			{ "computereyes", L"ComputerEyes Video Acquisition System",
				L"Video capture device by Digital Vision, Inc. connecting to joystick ports 1 and 2."
			},
			{ "corvus", L"Corvus Disk Interface",
				L"External hard drive connected to controller ports 3 and 4 of a 400/800. Additional handler software "
					L"is required to access the disk (not included)."
			},
			{ "dongle", L"Joystick port dongle",
				L"Small device attached to joystick port used to lock software operation to physical posesssion "
					L"of the dongle device. This form implements a simple mapping function where up to three bits output "
					L"by the computer produce up to four bits of output from the dongle."
			},
			{ "mpp1000e", L"Microbits MPP-1000E Modem",
				L"A 300 baud modem connecting to joystick port 2."
			},
			{ "simcovox", L"SimCovox",
				L"A joystick based Covox device made by Jakub Husak, plugging into ports 1 and 2.\n\nhttps://github.com/jhusak/atari8_simcovox_arduino_mega328p"
			},
			{ "supersalt", L"SuperSALT Test Assembly",
				L"Test device that is used with the SuperSALT cartridges to test joystick ports and the SIO port."
			},
			{ "xep80", L"XEP80",
				L"External 80-column video output that attaches to the joystick port and drives a separate display. "
					L"Additional handler software is required (provided on Additions disk)."
			},
		}
	},
	{
		L"Hard disks",
		"harddisk",
		{
			{ "harddisk", L"Hard disk",
				L"Hard drive or solid state drive. This device can be added as a sub-device to any parent device "
					L"that has an IDE, CompactFlash, SCSI, or SD Card interface."
			},
			{ "hdtempwritefilter", L"Temporary write filter",
				L"Allows writes to a read-only hard disk image by caching the writes in memory. Written data persists "
					L"across an emulation warm/cold reset, but is lost when the device is removed or the emulator is closed."
			},
			{ "hdvirtfat16", L"Virtual FAT16 hard disk",
				L"Virtual hard drive image created from files in a host directory, reflecting the files in a "
					L"synthesized FAT16-formatted partition. This is limited to 256MB of file content."
			},
			{ "hdvirtfat32", L"Virtual FAT32 hard disk",
				L"Virtual hard drive image created from files in a host directory, reflecting the files in a "
					L"synthesized FAT32-formatted partition."
			},
			{ "hdvirtsdfs", L"Virtual SDFS hard disk",
				L"Virtual hard drive image created from files in a host directory, reflecting the files in a "
					L"synthesized SpartaDOS-formatted partition."
			}
		},
	},
	{
		L"Serial devices",
		"serial",
		{
			{ "parfilewriter", L"File writer",
				L"Writes all data output from a parallel or serial port to a file."
			},
			{ "loopback", L"Loopback",
				L"Simple plug that connects the transmit and receive lines together, looping back all transmitted data "
				L"to the receiver. Commonly used for testing."
			},
			{ "modem", L"Modem",
				L"Hayes compatible modem with connection simulated over TCP/IP."
			},
			{ "netserial", L"Networked serial port",
				L"Network to serial port bridge over TCP/IP."
			},
			{ "pipeserial", L"Named pipe serial port",
				L"Windows named pipe to serial port bridge. This bridges a serial port in the emulation to a named pipe, "
				L"allowing access from programs that read or write to a file path."
			},
			{ "serialsplitter", L"Serial splitter",
				L"Allows different connections for the input and output halves of a serial port."
			}
		}
	},
	{
		L"Parallel port devices",
		"parallel",
		{
			{ "825", L"825 80-Column Printer",
				L"80 column dot-matrix printer with a parallel port connection. Based on the Centronics 737 printer."
			},
			{ "parfilewriter", L"File writer",
				L"Writes all data output from a parallel or serial port to a file."
			},
			{ "par2ser", L"Parallel to serial adapter",
				L"Connects a parallel port output to a serial input."
			},
		}
	},
	{
		L"Disk drives (full emulation)",
		"sio",
		{
			{ "diskdrive810", L"810",
				L"Full 810 disk drive emulation, including 6507 CPU.\n"
					L"The 810 has a 40-track drive and only reads single density disks. It is the lowest common denominator among all "
					L"compatible disk drives and will not read any larger disk formats, such as enhanced or double density."
			},

			{ "diskdrive810archiver", L"810 Archiver",
				L"Full emulation for the 810 Archiver disk drive, a.k.a. 810 with \"The Chip\", including 6507 CPU."
			},

			{ "diskdrivehappy810", L"Happy 810",
				L"Full Happy 810 disk drive emulation, including 6507 CPU.\n"
					L"The Happy 810 adds track buffering and custom code execution capabilities to the 810 drive. It does not support "
					L"double density, however."
			},

			{ "diskdrive810turbo", L"810 Turbo",
				L"Full disk drive emulation for the 810 Turbo Double Density Conversion board, made by Neanderthal Computer Things (NCT). "
				L"This add-on to the standard 810 disk drive boosts the CPU speed from 500KHz to 1MHz, adds double-density support, "
				L"and adds 4K of memory.\n"
				L"Note that the standard 810 Turbo firmware does not support enhanced (medium) disks."
			},

			{ "diskdrive815", L"815",
				L"Full 815 disk drive emulation, including 6507 CPU.\n"
					L"The 815 is a dual disk drive supporting ONLY double density disks (256 bytes/sector). Currently only read-only "
					L"emulation is supported.\n"
					L"The firmware for the 815 is contained in two 2K chips that need to be combined into a single 4K image. The "
					L"chips are labeled A107 and A106 on the board and should be combined in that order."
			},

			{ "diskdrive1050", L"1050",
				L"Full 1050 disk drive emulation, including 6507 CPU.\n"
					L"The 1050 supports single density and enhanced density disks. True double density (256 bytes/sector) disks are not "
					L"supported."
			},

			{ "diskdrive1050duplicator", L"1050 Duplicator",
				L"Full 1050 Duplicator disk drive emulation, including 6507 CPU."
			},

			{ "diskdriveusdoubler", L"US Doubler",
				L"Full US Doubler disk drive emulation, including 6507 CPU.\n"
					L"The US Doubler is an enhanced 1050 drive that supports true double density and high speed operation."
			},

			{ "diskdrivespeedy1050", L"Speedy 1050",
				L"Full Speedy 1050 disk drive emulation, including 65C02 CPU.\n"
					L"The Speedy 1050 is an enhanced 1050 that supports double density, track buffering, and high speed operation.\n"
					L"NOTE: The Speedy 1050 may operate erratically in high-speed mode with NTSC computers due to marginal write timing. "
					L"Version 1.6 or later firmware is needed for reliable high-speed writes in NTSC."
			},

			{ "diskdrivespeedyxf", L"Speedy XF",
				L"Full Speedy XF disk drive emulation, including 65C02 CPU.\n"
					L"The Speedy XF is a modified XF551 drive that replaces the 8040 MCU with a 65C02 and adds 64K of ROM and 32K of RAM, "
					L"making it more similar to a Speedy 1050."
			},

			{ "diskdrivehappy1050", L"Happy 1050",
				L"Full Happy 1050 disk drive emulation, including 6502 CPU."
			},

			{ "diskdrivesuperarchiver", L"Super Archiver",
				L"Full Super Archiver disk drive emulation, including 6507 CPU."
			},

			{ "diskdrivesuperarchiverbw", L"Super Archiver w/BitWriter",
				L"Full emulation of a 1050 drive with the Super Archiver mod, including the BitWriter hardware which allows raw write capability."
			},

			{ "diskdrivetoms1050", L"TOMS 1050",
				L"Full TOMS 1050 disk drive emulation, including 6507 CPU."
			},

			{ "diskdrivetygrys1050", L"Tygrys 1050",
				L"Full Tygrys 1050 disk drive emulation, including 6507 CPU."
			},

			{ "diskdrive1050turbo", L"1050 Turbo",
				L"Full emulation of the 1050 Turbo disk drive modification by Bernhard Engl, including 6507 CPU."
			},

			{ "diskdrive1050turboii", L"1050 Turbo II",
				L"Full emulation of the 1050 Turbo II disk drive modification by Bernhard Engl, including 6507 CPU. This model is also known as Version 3.5 in some places."
			},

			{ "diskdriveisplate", L"I.S. Plate",
				L"Full emulation of the Innovated Software I.S. Plate modification for the 1050 disk drive (a.k.a. ISP or ISP Plate). The ISP "
				L"supports single, medium, and double density disks and track buffering."
			},

			{ "diskdriveindusgt", L"Indus GT",
				L"Full Indus GT disk drive emulation, including Z80 CPU and RamCharger. This will also work for TOMS Turbo Drive firmware.\n"
					L"The Indus GT supports single density, double density, and enhanced density formats. It does not, however, support double-sided disks."
			},

			{ "diskdrivexf551", L"XF551",
				L"Full XF551 disk drive emulation, including 8048 CPU.\n"
					L"The XF551 supports single density, double density, enhanced density, and double-sided double density formats."
			},

			{ "diskdriveatr8000", L"ATR8000",
				L"Full ATR8000 disk drive emulation, including Z80 CPU.\n"
					L"The ATR8000 supports up to four disk drives, either 5.25\" or 8\", as well as a built-in parallel "
					L"printer port and RS-232 serial port."
			},

			{ "diskdrivepercom", L"Percom RFD-40S1",
				L"Full Percom RFD-40S1 disk drive emulation, including 6809 CPU.\n"
					L"The RFD-40S1 supports up to four disk drives, which may be either single-sided or double-sided "
					L"and 40 or 80 track. Both single-density and double-density are supported by the hardware.\n"
					L"This will also work for the Astra 1001, which has compatible firmware with the RFD-40S1."
			},

			{ "diskdrivepercomat", L"Percom AT-88S1",
				L"Full Percom AT-88S1 disk drive emulation, including 6809 CPU.\n"
					L"The AT-88S1 supports up to four disk drives, which may be either single-sided or double-sided "
					L"and 40 or 80 track. Both single-density and double-density are supported by the hardware.\n"
					L"This device is the version without the printer interface; SPD firmware will not work on this device."
			},

			{ "diskdrivepercomatspd", L"Percom AT88-SPD",
				L"Full Percom AT88-SPD disk drive emulation, including 6809 CPU.\n"
					L"The AT88-SPD supports up to four disk drives, which may be either single-sided or double-sided "
					L"and 40 or 80 track. Both single-density and double-density are supported by the hardware.\n"
					L"This device is the version with the printer interface; non-SPD firmware will not work on this device."
			},

			{ "diskdriveamdc", L"Amdek AMDC-I/II",
				L"Full Amdek AMDC-I/II emulation, including 6809 CPU.\n"
					L"The AMDC-I/II has one or two internal 3\" disk drives, along with a port for two more external disk drives."
			},
		},
	},
	{
		L"Serial I/O bus devices",
		"sio",
		{
			{ "820", L"820 40-Column Printer",
				L"Basic 40 column dot-matrix printer, printing 3 7/8\" roll paper. Capable of 40 column conventional text and 29 character sideways text."
			},
			{ "820full", L"820 40-Column Printer (full emulation)",
				L"Basic 40 column dot-matrix printer, with full emulation of the 6507 microcontroller and dot matrix print rendering."
			},
			{ "835", L"835 Modem",
				L"A 300 baud modem that connects directly to the SIO port.\n"
			},
			{ "835full", L"835 Modem (full emulation)",
				L"A 300 baud modem that connects directly to the SIO port.\n"
					L"Full hardware emulation of 8048 microcontroller on the 835."
			},
			{ "850", L"850 Interface Module",
				L"A combination device with four RS-232 serial devices and a printer port. The serial ports "
					L"can be used to interface to a modem.\n"
					L"A R: handler is needed to use the serial ports of the 850. Depending on the emulation mode setting, "
					L"this can either be a simulated R: device or a real R: software handler. In Full emulation mode, "
					L"booting the computer without disk drives or with "
					L"the DOS 2.x AUTORUN.SYS will automatically load the R: handler from the 850; otherwise, "
					L"the tools in the Additions disk can be used to load the handler."
			},
			{ "850full", L"850 Interface Module (full emulation)",
				L"Full emulation of the 850 Interface Module's hardware and built-in controller. This requires 850 firmware "
					L"to function, and lacks acceleration support possible with the regular 850 emulation, but supports running "
					L"6502 code directly on the module."
			},
			{ "1020", L"1020 Color Printer",
				L"A four-color plotter that prints on roll paper with an 820-compatible printer protocol."
			},
			{ "1025", L"1025 80-Column Printer",
				L"80 column dot-matrix printer supporting double-width and condensed modes, adjustable line spacing, and international characters."
			},
			{ "1025full", L"1025 80-Column Printer (full emulation)",
				L"80 column dot-matrix printer supporting double-width and condensed modes, adjustable line spacing, and international characters."
			},
			{ "1029", L"1029 80-Column Printer",
				L"80 column dot-matrix printer supporting elongated text, adjustable line spacing, international characters, and bitmapped graphics."
			},
			{ "1029full", L"1029 80-Column Printer (full emulation)",
				L"80 column dot-matrix printer supporting elongated text, adjustable line spacing, international characters, and bitmapped graphics."
			},
			{ "1030", L"1030 Modem",
				L"A 300 baud modem that connects directly to the SIO port.\n"
					L"A T: handler is needed to use the 1030. Depending on the emulation mode setting, the T: "
					L"device can be simulated, or in Full mode the tools from the the Additions disk can be used to load "
					L"a software T: handler."
			},
			{ "1030full", L"1030 Modem (full emulation)",
				L"A 300 baud modem that connects directly to the SIO port.\n"
					L"Full hardware emulation of 8050 microcontroller on the 1030, including auto-booting of the "
					L"ModemLink firmware with no disk drive present."
			},
			{ "midimate", L"MidiMate",
				L"An SIO-based adapter for communicating with MIDI devices. This emulation links the MidiMate to the host "
					L"OS MIDI support. There is no connection to MIDI IN or to the SYNC inputs."
			},
			{ "pclink", L"PCLink",
				L"PC-based file server with SIO bus connection. Requires additional handler software to use, "
					L"included with recent versions of the SpartaDOS X Toolkit disk."
			},
			{ "pocketmodem", L"Pocket Modem",
				L"SIO-based modem capable of 110, 210, 300, and 500 baud operation. Requires an M: handler to use"
					L" (not included)."
			},
			{ "rverter", L"R-Verter",
				L"An adapter cable connecting a regular RS-232 serial device to the computer's SIO port.\n"
				L"An R: handler is needed to use the R-Verter. The R-Verter itself has no bootstrap capability, "
				L"so this handler must be loaded from disk or another source."
			},
			{ "sdrive", L"SDrive",
				L"A hardware disk emulator based on images stored on SD cards.\n"
				L"Currently, only raw sector access is implemented."
			},
			{ "sioserial", L"SIO serial adapter",
				L"An adapter between the SIO bus and a traditional serial port, similar to an SIO2PC or 10502PC adapter. "
				L"Allows connecting serial devices to the emulated SIO bus."
			},
			{ "sio2sd", L"SIO2SD",
				L"A hardware disk emulator based on images stored on SD cards.\n"
				L"Currently, only minimal configuration commands are implemented."
			},
			{ "sioclock", L"SIO Real-Time Clock",
				L"SIO-based real-time clock. This device implements APE, AspeQt, and SIO2USB RTC protocols."
			},
			{ "sx212", L"SX212 Modem",
				L"A 1200 baud modem that can be used either by RS-232 or SIO. This emulation is for the "
				L"SIO port connection.\n"
					L"An R: handler is needed to use the SX212. Depending on the emulation mode setting, the R: "
					L"device can be simulated, or in Full mode the tools from the the Additions disk can be used to load "
					L"a software R: handler."
			},
			{ "testsiopoll3", L"SIO Type 3 Poll Test Device",
				L"A fictitious SIO device for testing that implements the XL/XE operating system's boot-time handler "
					L"auto-load protocol (type 3 poll). The handler installs a T: device that simply eats "
					L"anything printed to it."
			},
			{ "testsiopoll4", L"SIO Type 4 Poll Test Device",
				L"A fictitious SIO device for testing that implements the XL/XE operating system's on demand handler "
					L"auto-load protocol (type 4 poll). The handler installs a T: device that simply eats "
					L"anything printed to it."
			},
			{ "testsiohs", L"SIO High Speed Test Device",
				L"A fictitious SIO device for testing that implements an ultra-high speed SIO device with an external clock. "
					L"The device ID is $31 and supports a pseudo-disk protocol."
			},
			{ "xm301", L"XM301 Modem",
				L"A 300 baud modem that connects directly to the SIO port, with auto-answer and audio support.\n"
					L"A T: handler is needed to use the XM301, which must be loaded from disk or included in software."
			},
		}
	},
	{
		L"High-level emulation (HLE) devices",
		"hle",
		{
			{ "hostfs", L"Host device (H:)",
				L"Adds an H: device to CIO to access files on the host computer. This can also be installed as D: for "
					L"programs that do disk access."
			},
			{ "printer", L"Printer (P:)",
				L"Reroutes text printed to P: to the Printer Output window in the emulator. 820 Printer emulation is also provided "
					L"for software that bypasses P:."
			},
			{ "browser", L"Browser (B:)",
				L"Adds a B: device that parses HTTP/HTTPS URLs written to it a line at a time and launches them in a web browser."
			},
		}
	},
	{
		L"Video source devices",
		"videosource",
		{
			{ "videogenerator", L"Video generator",
				L"Generates a static image frame for a composite video input."
			},
			{ "videostillimage", L"Video still image",
				L"Generates a still image frame for a composite video input from an image file."
			}
		}
	},
	{
		L"Add-on devices",
		"blackboxfloppy",
		{
			{ "blackboxfloppy", L"Black Box Floppy Board",
				L"Adds parallel bus based floppy drive support to the Black Box."
			}
		}
	},
	{
		L"Other devices",
		"other",
		{
			{ "custom", L"Custom device",
				L"Adds a custom device based on a device description file (*.atdevice). See Help for the custom device specification format."
			}
		}
	}
};

}

vdspan<const ATDeviceDefinition *const> ATGetDeviceCatalogDefinitions() {
	static const auto definitions=[] {
		std::vector<const ATDeviceDefinition *> result(std::begin(kCoreDefinitions),std::end(kCoreDefinitions));
		result.insert(result.end(),kATDeviceLibraryDefs.begin(),kATDeviceLibraryDefs.end());
		return result;
	}();
	return {definitions.data(),definitions.size()};
}

vdspan<const ATDeviceCatalogCategory> ATGetDeviceCatalogCategories() { return kCategories; }

void ATRegisterDeviceDefinitions(ATDeviceManager& manager) {
	for(const auto *definition:ATGetDeviceCatalogDefinitions())
		if(!manager.GetDeviceDefinition(definition->mpTag)) manager.AddDeviceDefinition(definition);
}
