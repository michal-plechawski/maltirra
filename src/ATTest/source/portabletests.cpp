// Altirra portable test manifest

#include <at/attest/portabletest.h>

bool ATTestAltirraArtifactingFilters(ATPortableTestContext& context);
bool ATTestAltirraArtifactingParams(ATPortableTestContext& context);
bool ATTestAltirraArtifactingEngine(ATPortableTestContext& context);
bool ATTestAltirraConsoleText(ATPortableTestContext& context);
bool ATTestAltirraArtifactingColorCorrect(ATPortableTestContext& context);
bool ATTestAltirraArtifactingNEON(ATPortableTestContext& context);
bool ATTestAltirraArtifactingNTSCNEON(ATPortableTestContext& context);
bool ATTestAltirraArtifactingPALNEON(ATPortableTestContext& context);
bool ATTestAltirraArtifactingPALScalar(ATPortableTestContext& context);
bool ATTestAltirraAudioRawSource(ATPortableTestContext& context);
bool ATTestAltirraAudioStockSamples(ATPortableTestContext& context);
bool ATTestAltirraBlockDevDiskAdapter(ATPortableTestContext& context);
bool ATTestAltirraCallback(ATPortableTestContext& context);
bool ATTestAltirraCartridgePort(ATPortableTestContext& context);
bool ATTestAltirraCIORegistration(ATPortableTestContext& context);
bool ATTestAltirraCIOFullTable(ATPortableTestContext& context);
bool ATTestAltirraCIOMemory(ATPortableTestContext& context);
bool ATTestAltirraCIOCommands(ATPortableTestContext& context);
bool ATTestAltirraCIOAsync(ATPortableTestContext& context);
bool ATTestAltirraCIOLifecycle(ATPortableTestContext& context);
bool ATTestAltirraCIOBytes(ATPortableTestContext& context);
bool ATTestAltirraCIOBurst(ATPortableTestContext& context);
bool ATTestAltirraCIOWriteAccel(ATPortableTestContext& context);
bool ATTestAltirraCIOWriteGuards(ATPortableTestContext& context);
bool ATTestAltirraCIOCPU(ATPortableTestContext& context);
bool ATTestAltirraCIOPBI(ATPortableTestContext& context);
bool ATTestAltirraCIOROM(ATPortableTestContext& context);
bool ATTestAltirraCIOPrinter(ATPortableTestContext& context);
bool ATTestAltirraCIOEditor(ATPortableTestContext& context);
bool ATTestAltirraCIOCassette(ATPortableTestContext& context);
bool ATTestAltirraVirtualScreenOutput(ATPortableTestContext& context);
bool ATTestAltirraVirtualScreenControls(ATPortableTestContext& context);
bool ATTestAltirraVirtualScreenEditing(ATPortableTestContext& context);
bool ATTestAltirraVirtualScreenScroll(ATPortableTestContext& context);
bool ATTestAltirraVirtualScreenResize(ATPortableTestContext& context);
bool ATTestAltirraVirtualScreenInput(ATPortableTestContext& context);
bool ATTestAltirraVirtualScreenKeyboard(ATPortableTestContext& context);
bool ATTestAltirraVirtualScreenModes(ATPortableTestContext& context);
bool ATTestAltirraVirtualScreenReset(ATPortableTestContext& context);
bool ATTestAltirraVirtualScreenCPU(ATPortableTestContext& context);
bool ATTestAltirraVirtualScreenLineInputMode(ATPortableTestContext& context);
bool ATTestAltirraBasicLoaderCommand(ATPortableTestContext& context);
bool ATTestAltirraBasicLoaderIO(ATPortableTestContext& context);
bool ATTestAltirraBasicLoaderTape(ATPortableTestContext& context);
bool ATTestAltirraBasicLoaderLifecycle(ATPortableTestContext& context);
bool ATTestAltirraProgramLoaderSegments(ATPortableTestContext& context);
bool ATTestAltirraProgramLoaderCPU(ATPortableTestContext& context);
bool ATTestAltirraProgramLoaderValidation(ATPortableTestContext& context);
bool ATTestAltirraProgramLoaderLifecycle(ATPortableTestContext& context);
bool ATTestAltirraProgramLoaderRandomization(ATPortableTestContext& context);
bool ATTestAltirraProgramLoaderSymbols(ATPortableTestContext& context);
bool ATTestAltirraProgramLoaderDisk(ATPortableTestContext& context);
bool ATTestAltirraProgramLoaderType3(ATPortableTestContext& context);
bool ATTestAltirraDeviceRegistration(ATPortableTestContext& context);
bool ATTestAltirraDeviceRollback(ATPortableTestContext& context);
bool ATTestAltirraDeviceCallbacks(ATPortableTestContext& context);
bool ATTestAltirraDeviceServices(ATPortableTestContext& context);
bool ATTestAltirraDeviceReconfigure(ATPortableTestContext& context);
bool ATTestAltirraDeviceSweep(ATPortableTestContext& context);
bool ATTestAltirraDevicePaths(ATPortableTestContext& context);
bool ATTestAltirraDeviceJSON(ATPortableTestContext& context);
bool ATTestAltirraDeviceAttachment(ATPortableTestContext& context);
bool ATTestAltirraDeviceSnapshots(ATPortableTestContext& context);
bool ATTestAltirraDeviceNVRAM(ATPortableTestContext& context);
bool ATTestAltirraDeviceStorage(ATPortableTestContext& context);
bool ATTestAltirraCPUTraceHistory(ATPortableTestContext& context);
bool ATTestAltirraCPUTraceModes(ATPortableTestContext& context);
bool ATTestAltirraCPUTraceContexts(ATPortableTestContext& context);
bool ATTestAltirraCPUTraceIdle(ATPortableTestContext& context);
bool ATTestAltirraCPUTraceBASIC(ATPortableTestContext& context);
bool ATTestAltirraCPUTraceLive(ATPortableTestContext& context);
bool ATTestAltirraCPUTraceOverflow(ATPortableTestContext& context);
bool ATTestAltirraCPUTraceLifecycle(ATPortableTestContext& context);
bool ATTestAltirraMathPackIntegers(ATPortableTestContext& context);
bool ATTestAltirraMathPackStrings(ATPortableTestContext& context);
bool ATTestAltirraMathPackArithmetic(ATPortableTestContext& context);
bool ATTestAltirraMathPackFunctions(ATPortableTestContext& context);
bool ATTestAltirraMathPackMemory(ATPortableTestContext& context);
bool ATTestAltirraMathPackHooks(ATPortableTestContext& context);
bool ATTestAltirraFastBootClear(ATPortableTestContext& context);
bool ATTestAltirraFastBootMemCheck(ATPortableTestContext& context);
bool ATTestAltirraFastBootChecksum(ATPortableTestContext& context);
bool ATTestAltirraFastBootLifecycle(ATPortableTestContext& context);
bool ATTestAltirraCartridgeMapping(ATPortableTestContext& context);
bool ATTestAltirraCartridgeDataBanking(ATPortableTestContext& context);
bool ATTestAltirraCartridgeAddressBanking(ATPortableTestContext& context);
bool ATTestAltirraCartridgeBountyBob(ATPortableTestContext& context);
bool ATTestAltirraCartridgeSIC(ATPortableTestContext& context);
bool ATTestAltirraCartridgeSC3D(ATPortableTestContext& context);
bool ATTestAltirraCartridgeCPU(ATPortableTestContext& context);
bool ATTestAltirraCartridgeFlash(ATPortableTestContext& context);
bool ATTestAltirraCartridgeRAM(ATPortableTestContext& context);
bool ATTestAltirraCartridgeTheCart(ATPortableTestContext& context);
bool ATTestAltirraCartridgeSnapshot(ATPortableTestContext& context);
bool ATTestAltirraCartridgeImages(ATPortableTestContext& context);
bool ATTestAltirraCartridgeLifecycle(ATPortableTestContext& context);
bool ATTestAltirraCartridgeModes(ATPortableTestContext& context);
bool ATTestAltirraCartridgeOSS(ATPortableTestContext& context);
bool ATTestAltirraCartridgeSmallROM(ATPortableTestContext& context);
bool ATTestAltirraCheatEngine(ATPortableTestContext& context);
bool ATTestAltirraConstants(ATPortableTestContext& context);
bool ATTestAltirraCompatDB(ATPortableTestContext& context);
bool ATTestAltirraCPUMemory(ATPortableTestContext& context);
bool ATTestAltirraCPUStates(ATPortableTestContext& context);
bool ATTestAltirraDisasm6502(ATPortableTestContext& context);
bool ATTestAltirraDisasmOtherCPUs(ATPortableTestContext& context);
bool ATTestAltirraDisasmContext(ATPortableTestContext& context);
bool ATTestAltirraDisasmReferences(ATPortableTestContext& context);
bool ATTestAltirraDisasmSymbols(ATPortableTestContext& context);
bool ATTestAltirraDisasmPrediction(ATPortableTestContext& context);
bool ATTestAltirraCPUVerifierAddressing(ATPortableTestContext& context);
bool ATTestAltirraCPUVerifierStack(ATPortableTestContext& context);
bool ATTestAltirraCPUVerifierInterrupts(ATPortableTestContext& context);
bool ATTestAltirraCPUVerifierKernel(ATPortableTestContext& context);
bool ATTestAltirraCPUVerifierMachine(ATPortableTestContext& context);
bool ATTestAltirraBreakpointPC(ATPortableTestContext& context);
bool ATTestAltirraBreakpointInstructions(ATPortableTestContext& context);
bool ATTestAltirraBreakpointTargets(ATPortableTestContext& context);
bool ATTestAltirraBreakpointMemory(ATPortableTestContext& context);
bool ATTestAltirraBreakpointRanges(ATPortableTestContext& context);
bool ATTestAltirraMainCPUBreakpoints(ATPortableTestContext& context);
bool ATTestAltirraMainCPU6502(ATPortableTestContext& context);
bool ATTestAltirraMainCPU65C02(ATPortableTestContext& context);
bool ATTestAltirraMainCPU816(ATPortableTestContext& context);
bool ATTestAltirraMainCPUAcceleration(ATPortableTestContext& context);
bool ATTestAltirraMainCPUHistory(ATPortableTestContext& context);
bool ATTestAltirraMainCPUSnapshot(ATPortableTestContext& context);
bool ATTestAltirraMainCPUDebug(ATPortableTestContext& context);
bool ATTestAltirraMainCPUInitialExtendedRegisters(ATPortableTestContext& context);
bool ATTestAltirraMainCPUDiagnostics(ATPortableTestContext& context);
bool ATTestAltirraCPULiveProfiler(ATPortableTestContext& context);
bool ATTestAltirraCovoxMemory(ATPortableTestContext& context);
bool ATTestAltirraCovoxAudio(ATPortableTestContext& context);
bool ATTestAltirraCovoxSnapshot(ATPortableTestContext& context);
bool ATTestAltirraCovoxDevice(ATPortableTestContext& context);
bool ATTestAltirraSimCovox(ATPortableTestContext& context);
bool ATTestAltirraSlightSIDTiming(ATPortableTestContext& context);
bool ATTestAltirraSlightSIDEnvelopes(ATPortableTestContext& context);
bool ATTestAltirraSlightSIDWaveforms(ATPortableTestContext& context);
bool ATTestAltirraSlightSIDFilters(ATPortableTestContext& context);
bool ATTestAltirraSlightSIDDevice(ATPortableTestContext& context);
bool ATTestAltirraMMUROM(ATPortableTestContext& context);
bool ATTestAltirraMMUBanking(ATPortableTestContext& context);
bool ATTestAltirraMMUConnections(ATPortableTestContext& context);
bool ATTestAltirraMMUAxlon(ATPortableTestContext& context);
bool ATTestAltirraMMUHighMemory(ATPortableTestContext& context);
bool ATTestAltirraMMULifecycle(ATPortableTestContext& context);
bool ATTestAltirraPortDirections(ATPortableTestContext& context);
bool ATTestAltirraPortTriggers(ATPortableTestContext& context);
bool ATTestAltirraPortPots(ATPortableTestContext& context);
bool ATTestAltirraPortTiming(ATPortableTestContext& context);
bool ATTestAltirraPortLifecycle(ATPortableTestContext& context);
bool ATTestAltirraLightPen(ATPortableTestContext& context);
bool ATTestAltirraInputRouting(ATPortableTestContext& context);
bool ATTestAltirraInput5200(ATPortableTestContext& context);
bool ATTestAltirraInputLightPen(ATPortableTestContext& context);
bool ATTestAltirraInputLifecycle(ATPortableTestContext& context);
bool ATTestAltirraInputMouse(ATPortableTestContext& context);
bool ATTestAltirraInputTrackball(ATPortableTestContext& context);
bool ATTestAltirraInputDriving(ATPortableTestContext& context);
bool ATTestAltirraInputPaddle(ATPortableTestContext& context);
bool ATTestAltirraInputJoystick(ATPortableTestContext& context);
bool ATTestAltirraInputTablet(ATPortableTestContext& context);
bool ATTestAltirraInputKeypad(ATPortableTestContext& context);
bool ATTestAltirraInputKeyboard(ATPortableTestContext& context);
bool ATTestAltirraInputPowerPad(ATPortableTestContext& context);
bool ATTestAltirraInputManagerButtons(ATPortableTestContext& context);
bool ATTestAltirraInputManagerModes(ATPortableTestContext& context);
bool ATTestAltirraInputManagerFlags(ATPortableTestContext& context);
bool ATTestAltirraInputManagerMaps(ATPortableTestContext& context);
bool ATTestAltirraInputManagerUnits(ATPortableTestContext& context);
bool ATTestAltirraInputManagerPersistence(ATPortableTestContext& context);
bool ATTestAltirraInputManagerAnalog(ATPortableTestContext& context);
bool ATTestAltirraInputManagerPointers(ATPortableTestContext& context);
bool ATTestAltirraInputManagerWheel(ATPortableTestContext& context);
bool ATTestAltirraInputKeyNames(ATPortableTestContext& context);
bool ATTestAltirraFirmwareTypes(ATPortableTestContext& context);
bool ATTestAltirraFirmwarePathIds(ATPortableTestContext& context);
bool ATTestAltirraFirmwareInternal(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalog(ATPortableTestContext& context);
bool ATTestAltirraFirmwareFiles(ATPortableTestContext& context);
bool ATTestAltirraFirmwareVFS(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogCategories(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogNamesAndAliases(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogSpecificLabels(ATPortableTestContext& context);
bool ATTestAltirraFirmwareScanDiscovery(ATPortableTestContext& context);
bool ATTestAltirraFirmwareScanFiltering(ATPortableTestContext& context);
bool ATTestAltirraFirmwareScanApplyAndDuplicates(ATPortableTestContext& context);
bool ATTestAltirraFirmwareScanSpecificAssignments(ATPortableTestContext& context);
bool ATTestAltirraFirmwareScanCancellation(ATPortableTestContext& context);
bool ATTestAltirraFirmwareSelectionAutoselectAndOwnership(ATPortableTestContext& context);
bool ATTestAltirraFirmwareSelectionKernelCompatibility(ATPortableTestContext& context);
bool ATTestAltirraFirmwareSelectionBasicAndOrdering(ATPortableTestContext& context);
bool ATTestAltirraFirmwareSelectionRefresh(ATPortableTestContext& context);
bool ATTestAltirraCassetteTransport(ATPortableTestContext& context);
bool ATTestAltirraCassetteLifecycle(ATPortableTestContext& context);
bool ATTestAltirraCassetteBlockRead(ATPortableTestContext& context);
bool ATTestAltirraCassetteBlockWrite(ATPortableTestContext& context);
bool ATTestAltirraCassetteSerial(ATPortableTestContext& context);
bool ATTestAltirraCassetteTurbo(ATPortableTestContext& context);
bool ATTestAltirraCassetteAudio(ATPortableTestContext& context);
bool ATTestAltirraCassetteDetection(ATPortableTestContext& context);
bool ATTestAltirraSIOCommandFrames(ATPortableTestContext& context);
bool ATTestAltirraSIOTimedSend(ATPortableTestContext& context);
bool ATTestAltirraSIOReceive(ATPortableTestContext& context);
bool ATTestAltirraSIORawLines(ATPortableTestContext& context);
bool ATTestAltirraSIORawReentry(ATPortableTestContext& context);
bool ATTestAltirraSIOAcceleration(ATPortableTestContext& context);
bool ATTestAltirraSIOAccelGuards(ATPortableTestContext& context);
bool ATTestAltirraSIOHooksCassette(ATPortableTestContext& context);
bool ATTestAltirraSIOSnapshot(ATPortableTestContext& context);
bool ATTestAltirraSIOLifecycle(ATPortableTestContext& context);
bool ATTestAltirraSIOClocks(ATPortableTestContext& context);
bool ATTestAltirraSIOSerialWire(ATPortableTestContext& context);
bool ATTestAltirraDiskInterfaceMedia(ATPortableTestContext& context);
bool ATTestAltirraDiskInterfaceClients(ATPortableTestContext& context);
bool ATTestAltirraDiskInterfaceSwap(ATPortableTestContext& context);
bool ATTestAltirraDiskInterfaceIndicators(ATPortableTestContext& context);
bool ATTestAltirraDiskInterfaceReentry(ATPortableTestContext& context);
bool ATTestAltirraDiskInterfaceFiles(ATPortableTestContext& context);
bool ATTestAltirraDiskInterfaceFolders(ATPortableTestContext& context);
bool ATTestAltirraDiskInterfaceAutoFlush(ATPortableTestContext& context);
bool ATTestAltirraDiskInterfaceErrors(ATPortableTestContext& context);
bool ATTestAltirraDiskInterfaceLifecycle(ATPortableTestContext& context);
bool ATTestAltirraDiskStatus(ATPortableTestContext& context);
bool ATTestAltirraDiskReadWrite(ATPortableTestContext& context);
bool ATTestAltirraDiskProtection(ATPortableTestContext& context);
bool ATTestAltirraDiskPERCOM(ATPortableTestContext& context);
bool ATTestAltirraDiskFormat(ATPortableTestContext& context);
bool ATTestAltirraDiskHighSpeed(ATPortableTestContext& context);
bool ATTestAltirraDiskWireRead(ATPortableTestContext& context);
bool ATTestAltirraDiskWireWrite(ATPortableTestContext& context);
bool ATTestAltirraDiskPhantoms(ATPortableTestContext& context);
bool ATTestAltirraDiskWeakSectors(ATPortableTestContext& context);
bool ATTestAltirraDiskHappyRAM(ATPortableTestContext& context);
bool ATTestAltirraDiskSnapshot(ATPortableTestContext& context);
bool ATTestAltirraDiskAudioTrace(ATPortableTestContext& context);
bool ATTestAltirraDiskLifecycle(ATPortableTestContext& context);
bool ATTestAltirraMemoryManager(ATPortableTestContext& context);
bool ATTestAltirraRTime8(ATPortableTestContext& context);
bool ATTestAltirraRVerter(ATPortableTestContext& context);
bool ATTestAltirraSCSIDisk(ATPortableTestContext& context);
bool ATTestAltirraThePill(ATPortableTestContext& context);
bool ATTestAltirraDebuggerSettings(ATPortableTestContext& context);
bool ATTestAltirraDiskTrace(ATPortableTestContext& context);
bool ATTestAltirraDiskProfile(ATPortableTestContext& context);
bool ATTestAltirraDiskVirtImageBase(ATPortableTestContext& context);
bool ATTestAltirraDiskVirtImage(ATPortableTestContext& context);
bool ATTestAltirraDiskVirtImageSDFS(ATPortableTestContext& context);
bool ATTestAltirraDirectoryWatcher(ATPortableTestContext& context);
bool ATTestAltirraErrorDecode(ATPortableTestContext& context);
bool ATTestAltirraFirmwareDetect(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCompatibilityHardwareModes(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCompatibilityMemoryModes(ATPortableTestContext& context);
bool ATTestAltirraInputDefs(ATPortableTestContext& context);
bool ATTestAltirraInputMap(ATPortableTestContext& context);
bool ATTestAltirraCPUHookManager(ATPortableTestContext& context);
bool ATTestAltirraIRQController(ATPortableTestContext& context);
bool ATTestAltirraHLEUtils(ATPortableTestContext& context);
bool ATTestAltirraGTIATables(ATPortableTestContext& context);
bool ATTestAltirraGTIARenderer(ATPortableTestContext& context);
bool ATTestAltirraHostDeviceUtils(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025UARTReceive(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025UARTRates(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025UARTTruncate(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025UARTTransmit(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025UARTPrint(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025UARTComplete(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025Command(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025CommandReset(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025DebugHistory(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025DebugCalls(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025ResetShutdown(ATPortableTestContext& context);
bool ATTestCoProc8051OpcodeMatrix(ATPortableTestContext& context);
bool ATTestCoProc65802ResetAndGoldenCycles(ATPortableTestContext& context);
bool ATTestCoProc65802NativeModesDirectPageAndStack(ATPortableTestContext& context);
bool ATTestCoProc65802BranchWrapAndReset(ATPortableTestContext& context);
bool ATTestCoProc65802BRKStackAndVector(ATPortableTestContext& context);
bool ATTestCoProc65802History(ATPortableTestContext& context);
bool ATTestCoProc65802BreakpointLifecycle(ATPortableTestContext& context);
bool ATTestCoProc65802SetExecStateNativeStackHigh(ATPortableTestContext& context);
bool ATTestCoProc65802SetExecStateNativeDecode(ATPortableTestContext& context);
bool ATTestCoProc8051PCWrap(ATPortableTestContext& context);
bool ATTestCoProc8051Arithmetic(ATPortableTestContext& context);
bool ATTestCoProc8051Decimal(ATPortableTestContext& context);
bool ATTestCoProc8051MulDiv(ATPortableTestContext& context);
bool ATTestCoProc8051StackEdges(ATPortableTestContext& context);
bool ATTestCoProc8051PortPins(ATPortableTestContext& context);
bool ATTestCoProc8051Reserved(ATPortableTestContext& context);
bool ATTestCoProc8051TimerWidths(ATPortableTestContext& context);
bool ATTestCoProc8051TimerReload(ATPortableTestContext& context);
bool ATTestCoProc8051TimerSplit(ATPortableTestContext& context);
bool ATTestCoProc8051TimerBaudSplit(ATPortableTestContext& context);
bool ATTestCoProc8051TimerGate(ATPortableTestContext& context);
bool ATTestCoProc8051TimerCounters(ATPortableTestContext& context);
bool ATTestCoProc8051TimerIRQ(ATPortableTestContext& context);
bool ATTestCoProc8051InterruptCycles(ATPortableTestContext& context);
bool ATTestCoProc8051PartialCycles(ATPortableTestContext& context);
bool ATTestCoProc8051TimerWrites(ATPortableTestContext& context);
bool ATTestCoProc8051INT1(ATPortableTestContext& context);
bool ATTestCoProc8051HistoryWrap(ATPortableTestContext& context);
bool ATTestCoProc8051Reset(ATPortableTestContext& context);
bool ATTestCoProc8051ExecState(ATPortableTestContext& context);
bool ATTestCoProc8051RegisterBanks(ATPortableTestContext& context);
bool ATTestCoProc8051Stack(ATPortableTestContext& context);
bool ATTestCoProc8051PortRMW(ATPortableTestContext& context);
bool ATTestCoProc8051SerialIRQ(ATPortableTestContext& context);
bool ATTestCoProc8051InterruptPriority(ATPortableTestContext& context);
bool ATTestCoProc8051ExternalINT0(ATPortableTestContext& context);
bool ATTestCoProc8051Timer0Mode0(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029ReceiveIdle(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029ReceiveBits(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029ReceiveTruncate(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029ReceiveReset(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029ZeroRate(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029Transmit(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029RoundTrip(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029CommandReset(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029ReadyIRQ(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029DebugHistory(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029DebugCalls(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029ResetShutdown(ATPortableTestContext& context);
bool ATTestCoProc8048TimerPrescaler(ATPortableTestContext& context);
bool ATTestCoProc8048TimerIRQEnable(ATPortableTestContext& context);
bool ATTestCoProc8048ProgramBanks(ATPortableTestContext& context);
bool ATTestCoProc8048IRQBanks(ATPortableTestContext& context);
bool ATTestCoProc8048IRQStatus(ATPortableTestContext& context);
bool ATTestAltirraVideo1090Layout(ATPortableTestContext& context);
bool ATTestAltirraVideo1090Glyphs(ATPortableTestContext& context);
bool ATTestAltirraVideo1090ScrollWrap(ATPortableTestContext& context);
bool ATTestAltirraVideo1090CharsetReload(ATPortableTestContext& context);
bool ATTestAltirraVideo1090BlankCharset(ATPortableTestContext& context);
bool ATTestAltirraVideo1090Invalidation(ATPortableTestContext& context);
bool ATTestAltirraVideo1090Cursor(ATPortableTestContext& context);
bool ATTestAltirraVideo1090CursorWrap(ATPortableTestContext& context);
bool ATTestAltirraVideo1090ResetImage(ATPortableTestContext& context);
bool ATTestAltirraVideo1090Text(ATPortableTestContext& context);
bool ATTestAltirraVideo1090TextBounds(ATPortableTestContext& context);
bool ATTestAltirraVideo1090Caret(ATPortableTestContext& context);
bool ATTestAltirraVideo1090Timing(ATPortableTestContext& context);
bool ATTestAltirraVideo1090Interfaces(ATPortableTestContext& context);
bool ATTestAltirraVideo1090Firmware(ATPortableTestContext& context);
bool ATTestAltirraVideo1090PBI(ATPortableTestContext& context);
bool ATTestAltirraVideo1090Registers(ATPortableTestContext& context);
bool ATTestAltirraVideo1090VRAMApertures(ATPortableTestContext& context);
bool ATTestAltirraVideo1090Activity(ATPortableTestContext& context);
bool ATTestAltirraVideo1090CPUFirmware(ATPortableTestContext& context);
bool ATTestAltirraVideo1090ResetShutdown(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3Layout(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3Glyphs(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3ScrollWrap(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3CharsetReload(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3BlankCharset(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3Blanking(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3Invalidation(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3Cursor(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3CursorWrap(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3Text(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3TextBounds(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3Caret(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3Timing(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3LargeGeometry(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3FullCell(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3PaddedRows(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3EmptyGeometry(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3ResetImage(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3Interfaces(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3Firmware(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3ROMBanks(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3RegistersAndVRAM(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3ControlStatus(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3CPUROM(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3ResetShutdown(ATPortableTestContext& context);
bool ATTestAltirraInterface850Interfaces(ATPortableTestContext& context);
bool ATTestAltirraInterface850Buses(ATPortableTestContext& context);
bool ATTestAltirraInterface850Settings(ATPortableTestContext& context);
bool ATTestAltirraInterface850Firmware(ATPortableTestContext& context);
bool ATTestAltirraInterface850ROMExecution(ATPortableTestContext& context);
bool ATTestAltirraInterface850MemoryBanks(ATPortableTestContext& context);
bool ATTestAltirraInterface850MemoryAliases(ATPortableTestContext& context);
bool ATTestAltirraInterface850ROMMirrors(ATPortableTestContext& context);
bool ATTestAltirraInterface850RIOTRegisters(ATPortableTestContext& context);
bool ATTestAltirraInterface850RIOTTimers(ATPortableTestContext& context);
bool ATTestAltirraInterface850DebugHistory(ATPortableTestContext& context);
bool ATTestAltirraInterface850StepOverOut(ATPortableTestContext& context);
bool ATTestAltirraInterface850SerialStatus(ATPortableTestContext& context);
bool ATTestAltirraInterface850ControlLines(ATPortableTestContext& context);
bool ATTestAltirraInterface850Parallel(ATPortableTestContext& context);
bool ATTestAltirraInterface850SerialTransmit(ATPortableTestContext& context);
bool ATTestAltirraInterface850BaudRates(ATPortableTestContext& context);
bool ATTestAltirraInterface850AutoBaud(ATPortableTestContext& context);
bool ATTestAltirraInterface850Framing(ATPortableTestContext& context);
bool ATTestAltirraInterface850ShortStart(ATPortableTestContext& context);
bool ATTestAltirraInterface850SerialReceive(ATPortableTestContext& context);
bool ATTestAltirraInterface850ReceiveQueue(ATPortableTestContext& context);
bool ATTestAltirraInterface850ReceiveReset(ATPortableTestContext& context);
bool ATTestAltirraInterface850Detach(ATPortableTestContext& context);
bool ATTestAltirraInterface850SIOReceive(ATPortableTestContext& context);
bool ATTestAltirraInterface850SIOReset(ATPortableTestContext& context);
bool ATTestAltirraInterface850SIOTransmit(ATPortableTestContext& context);
bool ATTestAltirraInterface850ConcurrentReceive(ATPortableTestContext& context);
bool ATTestAltirraInterface850ZeroRate(ATPortableTestContext& context);
bool ATTestAltirraInterface850Shutdown(ATPortableTestContext& context);
bool ATTestAltirraInterface850RoundTrip(ATPortableTestContext& context);
bool ATTestAltirraInterface850ResetInputs(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyRead(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyWrite(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyCPUTransfer(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyDriveSelect(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppySideMappings(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyWriteProtect(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyMediaChange(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppySeek(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyManualIndex(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyLiveRemap(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyFastSync(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyAudioToggle(ATPortableTestContext& context);
bool ATTestEmulationVIAPorts(ATPortableTestContext& context);
bool ATTestEmulationVIALatches(ATPortableTestContext& context);
bool ATTestEmulationVIAEdges(ATPortableTestContext& context);
bool ATTestEmulationVIASecondaryEdges(ATPortableTestContext& context);
bool ATTestEmulationVIANoHandshake(ATPortableTestContext& context);
bool ATTestEmulationVIAHandshake(ATPortableTestContext& context);
bool ATTestEmulationVIATimer1(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Reset(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxInterfaces(ATPortableTestContext& context);
bool ATTestAltirraMIOInterfaces(ATPortableTestContext& context);
bool ATTestAltirraIDEGeometry(ATPortableTestContext& context);
bool ATTestAltirraIDESoloSlave(ATPortableTestContext& context);
bool ATTestAltirraXELCFInterfaces(ATPortableTestContext& context);
bool ATTestAltirraRapidusFlashHighRead(ATPortableTestContext& context);
bool ATTestAltirraRapidusFlashID(ATPortableTestContext& context);
bool ATTestAltirraRapidusFlashLowID(ATPortableTestContext& context);
bool ATTestAltirraRapidusFlashCrossWindow(ATPortableTestContext& context);
bool ATTestAltirraRapidusFlashHighProgram(ATPortableTestContext& context);
bool ATTestAltirraRapidusFlashLowProgram(ATPortableTestContext& context);
bool ATTestAltirraRapidusFlashErase(ATPortableTestContext& context);
bool ATTestAltirraRapidusFirmwareDirty(ATPortableTestContext& context);
bool ATTestAltirraRapidusNoIndicators(ATPortableTestContext& context);
bool ATTestAltirraRapidusEEPROMReadWrite(ATPortableTestContext& context);
bool ATTestAltirraRapidusEEPROMWrap(ATPortableTestContext& context);
bool ATTestAltirraRapidusEEPROMIgnore(ATPortableTestContext& context);
bool ATTestAltirraRapidusEEPROMPersistence(ATPortableTestContext& context);
bool ATTestAltirraRapidusEEPROMReset(ATPortableTestContext& context);
bool ATTestAltirraRapidusSRAM(ATPortableTestContext& context);
bool ATTestAltirraRapidusSRAMWriteThrough(ATPortableTestContext& context);
bool ATTestAltirraRapidusFastMem0(ATPortableTestContext& context);
bool ATTestAltirraRapidusSRAMHardwareWindow(ATPortableTestContext& context);
bool ATTestAltirraRapidusSRAMPB4(ATPortableTestContext& context);
bool ATTestAltirraRapidusSRAMBasic(ATPortableTestContext& context);
bool ATTestAltirraRapidusSRAMSelfTest(ATPortableTestContext& context);
bool ATTestAltirraRapidusExtendedSRAM(ATPortableTestContext& context);
bool ATTestAltirraRapidusLinearSDRAM(ATPortableTestContext& context);
bool ATTestAltirraRapidusBankedSDRAM(ATPortableTestContext& context);
bool ATTestAltirraRapidusBankZeroWrap(ATPortableTestContext& context);
bool ATTestAltirraRapidusKernelOverride(ATPortableTestContext& context);
bool ATTestAltirraRapidusKernelPreLock(ATPortableTestContext& context);
bool ATTestAltirraRapidusHardwareMirror(ATPortableTestContext& context);
bool ATTestAltirraRapidusHardwareProtect(ATPortableTestContext& context);
bool ATTestAltirraRapidusCPU6502(ATPortableTestContext& context);
bool ATTestAltirraRapidusCPU816(ATPortableTestContext& context);
bool ATTestAltirraRapidusCPUFastSRAM(ATPortableTestContext& context);
bool ATTestAltirraU1MBStateRegisters(ATPortableTestContext& context);
bool ATTestAltirraU1MBStatePBIEnable(ATPortableTestContext& context);
bool ATTestAltirraU1MBStatePBIBank(ATPortableTestContext& context);
bool ATTestAltirraU1MBStateSDXModule(ATPortableTestContext& context);
bool ATTestAltirraU1MBStateHooks(ATPortableTestContext& context);
bool ATTestAltirraU1MBStateMissing(ATPortableTestContext& context);
bool ATTestAltirraU1MBStateColdFlag(ATPortableTestContext& context);
bool ATTestAltirraU1MBStateLegacy(ATPortableTestContext& context);
bool ATTestAltirraU1MBStateVersion(ATPortableTestContext& context);
bool ATTestAltirraU1MBStateAccuracy(ATPortableTestContext& context);
bool ATTestAltirraU1MBStateExternalCart(ATPortableTestContext& context);
bool ATTestAltirraU1MBInterfaces(ATPortableTestContext& context);
bool ATTestAltirraU1MBResetDefaults(ATPortableTestContext& context);
bool ATTestAltirraU1MBSdxBanks(ATPortableTestContext& context);
bool ATTestAltirraU1MBMemoryModes(ATPortableTestContext& context);
bool ATTestAltirraU1MBKernelBanks(ATPortableTestContext& context);
bool ATTestAltirraU1MBBasicBanks(ATPortableTestContext& context);
bool ATTestAltirraU1MBGameBanks(ATPortableTestContext& context);
bool ATTestAltirraU1MBPreLockBanks(ATPortableTestContext& context);
bool ATTestAltirraU1MBConfigLock(ATPortableTestContext& context);
bool ATTestAltirraU1MBColdFlag(ATPortableTestContext& context);
bool ATTestAltirraU1MBSignalsAndPages(ATPortableTestContext& context);
bool ATTestAltirraU1MBIORAM(ATPortableTestContext& context);
bool ATTestAltirraU1MBPIADecode(ATPortableTestContext& context);
bool ATTestAltirraU1MBPBIMapping(ATPortableTestContext& context);
bool ATTestAltirraU1MBPBIRAM(ATPortableTestContext& context);
bool ATTestAltirraU1MBExternalCart(ATPortableTestContext& context);
bool ATTestAltirraU1MBPBIButton(ATPortableTestContext& context);
bool ATTestAltirraU1MBWarmReset(ATPortableTestContext& context);
bool ATTestAltirraU1MBCPU(ATPortableTestContext& context);
bool ATTestAltirraU1MBShutdown(ATPortableTestContext& context);
bool ATTestAltirraU1MBUninitialized(ATPortableTestContext& context);
bool ATTestAltirraU1MBDestruction(ATPortableTestContext& context);
bool ATTestAltirraU1MBFirmwareLoad(ATPortableTestContext& context);
bool ATTestAltirraU1MBFirmwareManager(ATPortableTestContext& context);
bool ATTestAltirraU1MBFlashIdentification(ATPortableTestContext& context);
bool ATTestAltirraU1MBFlashProgram(ATPortableTestContext& context);
bool ATTestAltirraU1MBFlashProtect(ATPortableTestContext& context);
bool ATTestAltirraU1MBFlashSave(ATPortableTestContext& context);
bool ATTestAltirraU1MBFlashErase(ATPortableTestContext& context);
bool ATTestAltirraU1MBFlashKernelWindows(ATPortableTestContext& context);
bool ATTestAltirraU1MBFlashBasicGame(ATPortableTestContext& context);
bool ATTestAltirraU1MBFlashPreLockKernel(ATPortableTestContext& context);
bool ATTestAltirraU1MBFlashPreLockBasicGame(ATPortableTestContext& context);
bool ATTestAltirraU1MBFlashControlShadows(ATPortableTestContext& context);
bool ATTestAltirraU1MBFlashDebugPeek(ATPortableTestContext& context);
bool ATTestAltirraU1MBFlashColdReset(ATPortableTestContext& context);
bool ATTestAltirraU1MBNoIndicators(ATPortableTestContext& context);
bool ATTestAltirraU1MBRTCSerialPolarities(ATPortableTestContext& context);
bool ATTestAltirraU1MBRTCNVRAMRangeAndWrap(ATPortableTestContext& context);
bool ATTestAltirraU1MBRTCAbortedTransfers(ATPortableTestContext& context);
bool ATTestAltirraU1MBRTCAccessAfterConfigLock(ATPortableTestContext& context);
bool ATTestAltirraU1MBRTCProfilePersistence(ATPortableTestContext& context);
bool ATTestAltirraU1MBRTCResetPreservesUserRAM(ATPortableTestContext& context);
bool ATTestAltirraU1MBRTCDiagnostics(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorAttach(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorRegisters(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorChannels(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorNTSC(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorPAL(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorOverflow(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorTone(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorMixedBuffer(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorMixedRetrigger(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorPreconfigured(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorRebind(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorRebindBackend(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorStereo(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorShutdown(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorDestruction(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorHeadless(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorReentrantDetach(ATPortableTestContext& context);
bool ATTestAltirraAudioMonitorInactive(ATPortableTestContext& context);
bool ATTestAltirraVGMHeaderAndClock(ATPortableTestContext& context);
bool ATTestAltirraVGMRejectsInvalidHeader(ATPortableTestContext& context);
bool ATTestAltirraVGMPlaybackTiming(ATPortableTestContext& context);
bool ATTestAltirraVGMStereoTiming(ATPortableTestContext& context);
bool ATTestAltirraVGMControlAndDuration(ATPortableTestContext& context);
bool ATTestAltirraVGMTruncatedCommand(ATPortableTestContext& context);
bool ATTestAltirraVGMWaitCodesAndSkippedCommands(ATPortableTestContext& context);
bool ATTestAltirraVGMPCMRAMSkip(ATPortableTestContext& context);
bool ATTestAltirraVGMDACWait(ATPortableTestContext& context);
bool ATTestAltirraVGMReservedCommands(ATPortableTestContext& context);
bool ATTestAltirraVGMReloadResetAndShutdown(ATPortableTestContext& context);
bool ATTestAltirraVGMEqualTimeOrder(ATPortableTestContext& context);
bool ATTestAltirraVGMDurationHours(ATPortableTestContext& context);
bool ATTestAltirraVGMLongDuration(ATPortableTestContext& context);
bool ATTestAltirraVGMTrailingWait(ATPortableTestContext& context);
bool ATTestAltirraVGMReloadWhilePlaying(ATPortableTestContext& context);
bool ATTestAltirraVGMFailedLoad(ATPortableTestContext& context);
bool ATTestAltirraVGMDestruction(ATPortableTestContext& context);
bool ATTestAltirraVGMUninitialized(ATPortableTestContext& context);
bool ATTestAltirraVGMControlCPU(ATPortableTestContext& context);
bool ATTestAltirraVGMCompressedMedia(ATPortableTestContext& context);
bool ATTestAltirra1400XLModemIncoming(ATPortableTestContext& context);
bool ATTestAltirra1400XLModemSerialTransfer(ATPortableTestContext& context);
bool ATTestAltirra1400XLModemPulseDial(ATPortableTestContext& context);
bool ATTestAltirra1400XLModemQueuedShutdown(ATPortableTestContext& context);
bool ATTestAltirra1450FullCPU(ATPortableTestContext& context);
bool ATTestAltirra1450FullPorts(ATPortableTestContext& context);
bool ATTestAltirra1450FullRAM(ATPortableTestContext& context);
bool ATTestAltirra1450FullLatchEcho(ATPortableTestContext& context);
bool ATTestAltirra1450FullBusyGate(ATPortableTestContext& context);
bool ATTestAltirra1450FullAttention(ATPortableTestContext& context);
bool ATTestAltirra1450FullBusCapacitance(ATPortableTestContext& context);
bool ATTestAltirra1450FullFDCRegisters(ATPortableTestContext& context);
bool ATTestAltirra1450FullWriteProtect(ATPortableTestContext& context);
bool ATTestAltirra1450FullDriveSelect(ATPortableTestContext& context);
bool ATTestAltirra1450FullReadSector(ATPortableTestContext& context);
bool ATTestAltirra1450FullWriteSector(ATPortableTestContext& context);
bool ATTestAltirra1450FullSeek(ATPortableTestContext& context);
bool ATTestAltirra1450FullHeadReset(ATPortableTestContext& context);
bool ATTestAltirra1450FullMediaChange(ATPortableTestContext& context);
bool ATTestAltirra1450FullMediaRemoval(ATPortableTestContext& context);
bool ATTestAltirra1450FullShutdownLive(ATPortableTestContext& context);
bool ATTestAltirra1450FullHistory(ATPortableTestContext& context);
bool ATTestAltirra1450FullDebugStep(ATPortableTestContext& context);
bool ATTestAltirra1450ImageSupport(ATPortableTestContext& context);
bool ATTestAltirra1450Audio(ATPortableTestContext& context);
bool ATTestAltirra1450Uninitialized(ATPortableTestContext& context);
bool ATTestAltirra1450MissingServices(ATPortableTestContext& context);
bool ATTestAltirra1450VerifyDelay(ATPortableTestContext& context);
bool ATTestAltirra1450DirtyNotification(ATPortableTestContext& context);
bool ATTestAltirra1450AttentionBridge(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullUninitialized(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullMissingServices(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullDestruction(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkCIOReceive(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkCIOTransmit(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkSIOReceive(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkSIOTransmit(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkInputTranslation(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkOutputTranslation(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkOutputParity(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkLFBackpressure(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkCarrierStatus(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkSpeedStatus(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkHangup(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkReinitialize(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkReset(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkQueuedShutdown(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkCIOUnthrottled(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkInputBackpressure(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkModeSwitch(ATPortableTestContext& context);
bool ATTestAltirraSX212NetworkOutgoing(ATPortableTestContext& context);
bool ATTestAltirraUIStatusDefaults(ATPortableTestContext& context);
bool ATTestAltirraUIAudioStatusLines(ATPortableTestContext& context);
bool ATTestAltirraKeyboardAlphabet(ATPortableTestContext& context);
bool ATTestAltirraKeyboardText(ATPortableTestContext& context);
bool ATTestAltirraKeyboardNames(ATPortableTestContext& context);
bool ATTestAltirraUIWatchFormatting(ATPortableTestContext& context);
bool ATTestAltirraExpressionArithmetic(ATPortableTestContext& context);
bool ATTestAltirraExpressionIntegerEdges(ATPortableTestContext& context);
bool ATTestAltirraExpressionBases(ATPortableTestContext& context);
bool ATTestAltirraExpressionLogical(ATPortableTestContext& context);
bool ATTestAltirraExpressionConditional(ATPortableTestContext& context);
bool ATTestAltirraExpressionMissingContext(ATPortableTestContext& context);
bool ATTestAltirraExpressionRegistersAndCache(ATPortableTestContext& context);
bool ATTestAltirraExpressionMemory(ATPortableTestContext& context);
bool ATTestAltirraExpressionMemoryBoundaries(ATPortableTestContext& context);
bool ATTestAltirraExpressionReturnAddresses(ATPortableTestContext& context);
bool ATTestAltirraExpressionHostVariables(ATPortableTestContext& context);
bool ATTestAltirraExpressionSymbolsAndSpaces(ATPortableTestContext& context);
bool ATTestAltirraExpressionImmediate(ATPortableTestContext& context);
bool ATTestAltirraExpressionMalformed(ATPortableTestContext& context);
bool ATTestAltirraExpressionRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraExpressionClone(ATPortableTestContext& context);
bool ATTestAltirraAssemblerLifecycle(ATPortableTestContext& context);
bool ATTestAltirraAssembler6502(ATPortableTestContext& context);
bool ATTestAltirraAssembler65C02(ATPortableTestContext& context);
bool ATTestAltirraAssembler65C816(ATPortableTestContext& context);
bool ATTestAltirraAssemblerWidths(ATPortableTestContext& context);
bool ATTestAltirraAssemblerBranches(ATPortableTestContext& context);
bool ATTestAltirraAssemblerLabels(ATPortableTestContext& context);
bool ATTestAltirraAssemblerExpressions(ATPortableTestContext& context);
bool ATTestAltirraAssemblerOriginAndStacking(ATPortableTestContext& context);
bool ATTestAltirraAssemblerRepeatPseudos(ATPortableTestContext& context);
bool ATTestAltirraAssemblerSkipPseudos(ATPortableTestContext& context);
bool ATTestAltirraAssemblerJumpPseudos(ATPortableTestContext& context);
bool ATTestAltirraAssemblerArithmeticPseudos(ATPortableTestContext& context);
bool ATTestAltirraAssemblerMoves(ATPortableTestContext& context);
bool ATTestAltirraAssemblerWideCompare(ATPortableTestContext& context);
bool ATTestAltirraAssemblerErrorsAtomic(ATPortableTestContext& context);
bool ATTestAltirraAssemblerMetadataAtomic(ATPortableTestContext& context);
bool ATTestAltirraAssemblerReentry(ATPortableTestContext& context);
bool ATTestAltirraAssemblerReleaseDuringOutput(ATPortableTestContext& context);
bool ATTestAltirraAssemblerProductionCPU(ATPortableTestContext& context);
bool ATTestAltirraAssemblerProductionArithmetic(ATPortableTestContext& context);
bool ATTestAltirraAssemblerProductionWide(ATPortableTestContext& context);
bool ATTestAltirraAssemblerProductionPostincrement(ATPortableTestContext& context);
bool ATTestAltirraAssemblerProductionMachine(ATPortableTestContext& context);
bool ATTestAltirraCS8900ALifecycle(ATPortableTestContext& context);
bool ATTestAltirraCS8900AProduct(ATPortableTestContext& context);
bool ATTestAltirraCS8900AResetRegisters(ATPortableTestContext& context);
bool ATTestAltirraCS8900APageRegisters(ATPortableTestContext& context);
bool ATTestAltirraCS8900APointer(ATPortableTestContext& context);
bool ATTestAltirraCS8900AAutoIncrement(ATPortableTestContext& context);
bool ATTestAltirraCS8900AUnicast(ATPortableTestContext& context);
bool ATTestAltirraCS8900ABroadcast(ATPortableTestContext& context);
bool ATTestAltirraCS8900AFilter(ATPortableTestContext& context);
bool ATTestAltirraCS8900AReceiveQueue(ATPortableTestContext& context);
bool ATTestAltirraCS8900AReceiveSkip(ATPortableTestContext& context);
bool ATTestAltirraCS8900AReceiveEvent(ATPortableTestContext& context);
bool ATTestAltirraCS8900AReceiveOdd(ATPortableTestContext& context);
bool ATTestAltirraCS8900AReceivePadding(ATPortableTestContext& context);
bool ATTestAltirraCS8900AReceiveBounds(ATPortableTestContext& context);
bool ATTestAltirraCS8900AQueueCapacity(ATPortableTestContext& context);
bool ATTestAltirraCS8900ATransmit(ATPortableTestContext& context);
bool ATTestAltirraCS8900ATransmitBounds(ATPortableTestContext& context);
bool ATTestAltirraCS8900AResetTransfer(ATPortableTestContext& context);
bool ATTestAltirraCS8900AEthernetBus(ATPortableTestContext& context);
bool ATTestAltirraEthernetClockUnits(ATPortableTestContext& context);
bool ATTestAltirraEthernetClockOrder(ATPortableTestContext& context);
bool ATTestAltirraEthernetClockCancelRoot(ATPortableTestContext& context);
bool ATTestAltirraEthernetClockCancelInterior(ATPortableTestContext& context);
bool ATTestAltirraEthernetClockReuse(ATPortableTestContext& context);
bool ATTestAltirraEthernetClockImmediate(ATPortableTestContext& context);
bool ATTestAltirraEthernetClockWrap(ATPortableTestContext& context);
bool ATTestAltirraEthernetClockLongDeadline(ATPortableTestContext& context);
bool ATTestAltirraEthernetClockRearm(ATPortableTestContext& context);
bool ATTestAltirraEthernetClockShutdown(ATPortableTestContext& context);
bool ATTestAltirraDragonCartSettingsDefaults(ATPortableTestContext& context);
bool ATTestAltirraDragonCartSettingsRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraDragonCartSettingsPorts(ATPortableTestContext& context);
bool ATTestAltirraDragonCartMemoryMapping(ATPortableTestContext& context);
bool ATTestAltirraDragonCartDebugReads(ATPortableTestContext& context);
bool ATTestAltirraDragonCartColdReset(ATPortableTestContext& context);
bool ATTestAltirraDragonCartShutdown(ATPortableTestContext& context);
bool ATTestAltirraDragonCartDiagnosticsNone(ATPortableTestContext& context);
bool ATTestAltirraDragonCartDiagnosticsNAT(ATPortableTestContext& context);
bool ATTestAltirraDragonCartPCapHeader(ATPortableTestContext& context);
bool ATTestAltirraDragonCartPCapFrames(ATPortableTestContext& context);
bool ATTestAltirraDragonCartPCapClose(ATPortableTestContext& context);
bool ATTestAltirraDragonCartPCapReset(ATPortableTestContext& context);
bool ATTestAltirraDragonCartPCapReopen(ATPortableTestContext& context);
bool ATTestAltirraDragonCartPCapOpenError(ATPortableTestContext& context);
bool ATTestAltirraDragonCartGatewayARP(ATPortableTestContext& context);
bool ATTestAltirraDragonCartVXLAN(ATPortableTestContext& context);
bool ATTestAltirraDragonCartNATUDP(ATPortableTestContext& context);
bool ATTestAltirraDragonCartDeviceFactory(ATPortableTestContext& context);
bool ATTestAltirraDragonCartDeviceReconfigure(ATPortableTestContext& context);
bool ATTestAltirraDragonCartSimulator(ATPortableTestContext& context);
bool ATTestAltirraDebuggerHostValidation(ATPortableTestContext& context);
bool ATTestAltirraDebuggerBinding(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMemoryCommands(ATPortableTestContext& context);
bool ATTestAltirraDebuggerFill(ATPortableTestContext& context);
bool ATTestAltirraDebuggerRegisters(ATPortableTestContext& context);
bool ATTestAltirraDebuggerSymbols(ATPortableTestContext& context);
bool ATTestAltirraDebuggerAliases(ATPortableTestContext& context);
bool ATTestAltirraDebuggerQueue(ATPortableTestContext& context);
bool ATTestAltirraDebuggerAssembler(ATPortableTestContext& context);
bool ATTestAltirraDebuggerPCBreakpoint(ATPortableTestContext& context);
bool ATTestAltirraDebuggerCurrentPCSkip(ATPortableTestContext& context);
bool ATTestAltirraDebuggerConsoleHost(ATPortableTestContext& context);
bool ATTestAltirraDebuggerSourceNavigation(ATPortableTestContext& context);
bool ATTestAltirraDebuggerSourceRejected(ATPortableTestContext& context);
bool ATTestAltirraDebuggerOutputRouting(ATPortableTestContext& context);
bool ATTestAltirraDebuggerNestedOutputRouting(ATPortableTestContext& context);
bool ATTestAltirraDebuggerBreakpointOutputRouting(ATPortableTestContext& context);
bool ATTestAltirraDebuggerThreadOutput(ATPortableTestContext& context);
bool ATTestAltirraDebuggerTargetRemoval(ATPortableTestContext& context);
bool ATTestAltirraSDriveRead(ATPortableTestContext& context);
bool ATTestAltirraSDriveWrite(ATPortableTestContext& context);
bool ATTestAltirraSDriveBounds(ATPortableTestContext& context);
bool ATTestAltirraSDriveMissingAndReadOnly(ATPortableTestContext& context);
bool ATTestAltirraSDriveShortTransfers(ATPortableTestContext& context);
bool ATTestAltirraSDriveAddressing(ATPortableTestContext& context);
bool ATTestAltirraSDriveWireRead(ATPortableTestContext& context);
bool ATTestAltirraSDriveWireWrite(ATPortableTestContext& context);
bool ATTestAltirraSDriveChecksumAbort(ATPortableTestContext& context);
bool ATTestAltirraSDriveResetAndMedia(ATPortableTestContext& context);
bool ATTestAltirraSDriveLifecycle(ATPortableTestContext& context);
bool ATTestAltirraSDriveHighSpeed(ATPortableTestContext& context);
bool ATTestAltirraSIO2SDStatus(ATPortableTestContext& context);
bool ATTestAltirraSIO2SDMappings(ATPortableTestContext& context);
bool ATTestAltirraSIO2SDDirectory(ATPortableTestContext& context);
bool ATTestAltirraSIO2SDWrites(ATPortableTestContext& context);
bool ATTestAltirraSIO2SDUnhandled(ATPortableTestContext& context);
bool ATTestAltirraSIO2SDWire(ATPortableTestContext& context);
bool ATTestAltirraSIO2SDHighSpeed(ATPortableTestContext& context);
bool ATTestAltirraSIO2SDForcedHighSpeed(ATPortableTestContext& context);
bool ATTestAltirraSIO2SDLifecycle(ATPortableTestContext& context);
bool ATTestAltirraSDriveFullMachine(ATPortableTestContext& context);
bool ATTestAltirraSIO2SDFullMachine(ATPortableTestContext& context);
bool ATTestAltirraWarpOSBinding(ATPortableTestContext& context);
bool ATTestAltirraWarpOSMissingFirmware(ATPortableTestContext& context);
bool ATTestAltirraWarpOSFirmwareValidation(ATPortableTestContext& context);
bool ATTestAltirraWarpOSNVRAM(ATPortableTestContext& context);
bool ATTestAltirraWarpOSMenuOverride(ATPortableTestContext& context);
bool ATTestAltirraWarpOSWriteSelection(ATPortableTestContext& context);
bool ATTestAltirraWarpOSKeepCurrent(ATPortableTestContext& context);
bool ATTestAltirraWarpOSReadback(ATPortableTestContext& context);
bool ATTestAltirraWarpOSInvalidCommands(ATPortableTestContext& context);
bool ATTestAltirraWarpOSGlitchAndReset(ATPortableTestContext& context);
bool ATTestAltirraWarpOSReinitialize(ATPortableTestContext& context);
bool ATTestAltirraWarpOSCPUExecution(ATPortableTestContext& context);
bool ATTestAltirraWarpOSFirmwareReload(ATPortableTestContext& context);
bool ATTestAltirraWarpOSFullMachine(ATPortableTestContext& context);
bool ATTestVeronicaPortableInterfaces(ATPortableTestContext& context);
bool ATTestVeronicaPortableMappedRange(ATPortableTestContext& context);
bool ATTestVeronicaPortableColdReset(ATPortableTestContext& context);
bool ATTestVeronicaPortableWindowBanking(ATPortableTestContext& context);
bool ATTestVeronicaPortableCoProcessorExecution(ATPortableTestContext& context);
bool ATTestVeronicaPortableHistory(ATPortableTestContext& context);
bool ATTestVeronicaPortableShutdownReinitialize(ATPortableTestContext& context);
bool ATTestVeronicaPortableRegisterMirrors(ATPortableTestContext& context);
bool ATTestVeronicaPortableAllMainBanksAndGating(ATPortableTestContext& context);
bool ATTestVeronicaPortableCoProcessorWindows(ATPortableTestContext& context);
bool ATTestVeronicaPortableMemoryBoundsAndHandlers(ATPortableTestContext& context);
bool ATTestVeronicaPortableHistoryExecution(ATPortableTestContext& context);
bool ATTestVeronicaPortableBreakpoints(ATPortableTestContext& context);
bool ATTestVeronicaPortableStepIntoOverOut(ATPortableTestContext& context);
bool ATTestVeronicaPortableStepOverCall(ATPortableTestContext& context);
bool ATTestVeronicaPortableStepCancellation(ATPortableTestContext& context);
bool ATTestVeronicaPortableFullMachine(ATPortableTestContext& context);
bool ATTestVeronicaPortableDebuggerSession(ATPortableTestContext& context);
bool ATTestBlockFilterPortableInterfacesAndBacking(ATPortableTestContext& context);
bool ATTestBlockFilterPortableOverlayAndReadThrough(ATPortableTestContext& context);
bool ATTestBlockFilterPortableMultiSectorGroups(ATPortableTestContext& context);
bool ATTestBlockFilterPortableSnapshotRestore(ATPortableTestContext& context);
bool ATTestBlockFilterPortableSkipStorageSnapshot(ATPortableTestContext& context);
bool ATTestBlockFilterPortableClearAndReuse(ATPortableTestContext& context);
bool ATTestBlockFilterPortableRawImageBasePreserved(ATPortableTestContext& context);
bool ATTestBlockFilterPortableSnapshotRejectsTruncatedSector(ATPortableTestContext& context);
bool ATTestDevicesSIOClockFactory(ATPortableTestContext& context);
bool ATTestDevicesSIOClockAPETime(ATPortableTestContext& context);
bool ATTestDevicesSIOClockAspeQt(ATPortableTestContext& context);
bool ATTestDevicesSIOClockSIO2USB(ATPortableTestContext& context);
bool ATTestDevicesSIOClockUnhandled(ATPortableTestContext& context);
bool ATTestDevicesSIOClockAPETimeWire(ATPortableTestContext& context);
bool ATTestDevicesSIOClockAspeQtWire(ATPortableTestContext& context);
bool ATTestDevicesSIOClockSIO2USBWire(ATPortableTestContext& context);
bool ATTestDevicesSIOClockChecksumAndLifecycle(ATPortableTestContext& context);
bool ATTestDevicesSIOClockFullMachine(ATPortableTestContext& context);
bool ATTestAltirraDongleFactorySettings(ATPortableTestContext& context);
bool ATTestAltirraDongleMappingThroughRealPIA(ATPortableTestContext& context);
bool ATTestAltirraDonglePortSelection(ATPortableTestContext& context);
bool ATTestAltirraDongleRemovalDetachesPIAInput(ATPortableTestContext& context);
bool ATTestAltirraDongleSettingsUpdateRefreshesPort(ATPortableTestContext& context);
bool ATTestAltirraDongleLiveRebind(ATPortableTestContext& context);
bool ATTestAltirraDongleFullMachine(ATPortableTestContext& context);
bool ATTestAltirraSerialLeavesDefinitionsAndIdleStatus(ATPortableTestContext& context);
bool ATTestAltirraLoopbackDeferredLatestByte(ATPortableTestContext& context);
bool ATTestAltirraLoopbackFramingFlushAndShutdown(ATPortableTestContext& context);
bool ATTestAltirraSerialSplitterRoutesAndDrains(ATPortableTestContext& context);
bool ATTestAltirraLoopbackFramingThresholds(ATPortableTestContext& context);
bool ATTestAltirraSerialLeavesFullMachine(ATPortableTestContext& context);
bool ATTestAltirraParFileWriterBinaryAppendAndSettings(ATPortableTestContext& context);
bool ATTestAltirraParFileWriterTextTranslation(ATPortableTestContext& context);
bool ATTestAltirraParFileWriterSerialAndErrorRecovery(ATPortableTestContext& context);
bool ATTestAltirraParallelToSerialUsesAttachedWriter(ATPortableTestContext& context);
bool ATTestAltirraParFileWriterTextSessionBoundaries(ATPortableTestContext& context);
bool ATTestAltirraParFileWriterTextModeBoundaries(ATPortableTestContext& context);
bool ATTestAltirraTestSIOPollDiscoveryAndHandlerBlocks(ATPortableTestContext& context);
bool ATTestAltirraTestSIOPollResetAndType4(ATPortableTestContext& context);
bool ATTestAltirraTestSIOPollShutdownUnregisters(ATPortableTestContext& context);
bool ATTestAltirraTestSIOHighSpeedGetChecksum(ATPortableTestContext& context);
bool ATTestAltirraTestSIOHighSpeedSectorWrapChecksum(ATPortableTestContext& context);
bool ATTestAltirraTestSIOHighSpeedRejectsAndStops(ATPortableTestContext& context);
bool ATTestAltirraTestSIOHighSpeedAbortStopsRawTransfer(ATPortableTestContext& context);
bool ATTestAltirraTestSIOHighSpeedLongGet(ATPortableTestContext& context);
bool ATTestAltirraTestSIOPollFullMachineHandler(ATPortableTestContext& context);
bool ATTestAltirraCorvusParametersAndReset(ATPortableTestContext& context);
bool ATTestAltirraCorvusReadWriteSectorAndBounds(ATPortableTestContext& context);
bool ATTestAltirraCorvusReadOnlyFailureAndPrepFirmware(ATPortableTestContext& context);
bool ATTestAltirraCorvusActualPIAAndBus(ATPortableTestContext& context);
bool ATTestAltirraCorvusNoMediaAndCommandTimeout(ATPortableTestContext& context);
bool ATTestAltirraCorvusPrepFirmwareWriteAndVerify(ATPortableTestContext& context);
bool ATTestAltirraCorvusAltPortInitialClock(ATPortableTestContext& context);
bool ATTestAltirraCorvusFullMachinePIA(ATPortableTestContext& context);
bool ATTestAltirraExeLoaderFirmwareAndStatus(ATPortableTestContext& context);
bool ATTestAltirraExeLoaderSegmentSequenceAndRunAddress(ATPortableTestContext& context);
bool ATTestAltirraExeLoaderChunkingAndNoBasicPreload(ATPortableTestContext& context);
bool ATTestAltirraExeLoaderMalformedAndShutdown(ATPortableTestContext& context);
bool ATTestAltirraExeLoaderExplicitRunAddressAndEOF(ATPortableTestContext& context);
bool ATTestAltirraExeLoaderBootsXEXWithoutRUNAD(ATPortableTestContext& context);
bool ATTestAltirraExeLoaderNoBasicInitExecution(ATPortableTestContext& context);
bool ATTestDevicesNetSerialSettingsAndPortBounds(ATPortableTestContext& context);
bool ATTestAltirraPipeSerialFactorySettings(ATPortableTestContext& context);
bool ATTestAltirraDeviceCatalogDefinitions(ATPortableTestContext& context);
bool ATTestAltirraDeviceCatalogDescriptions(ATPortableTestContext& context);
bool ATTestAltirraDeviceCatalogRegistration(ATPortableTestContext& context);
bool ATTestAltirraDeviceConfigurationAddUpdateRemove(ATPortableTestContext& context);
bool ATTestAltirraDeviceConfigurationExportImportRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraDeviceConfigurationRejectsBeforeReplace(ATPortableTestContext& context);
bool ATTestAltirraDeviceConfigurationPreservesProtectedDevices(ATPortableTestContext& context);
bool ATTestAltirraDeviceConfigurationAppendRollbackPreservesExistingTree(ATPortableTestContext& context);
bool ATTestAltirraGenericConfigPortablePipeSerial(ATPortableTestContext& context);
bool ATTestAltirraGenericConfigPortableMultiplexer(ATPortableTestContext& context);
bool ATTestAltirraGenericConfigPortablePrinter(ATPortableTestContext& context);
bool ATTestAltirraGenericConfigPortableBlackBoxFloppy(ATPortableTestContext& context);
bool ATTestAltirraGenericConfigPortable1020(ATPortableTestContext& context);
bool ATTestAltirraGenericConfigPortableVideoStillImage(ATPortableTestContext& context);
bool ATTestAltirraConfigValidationDecimalAndBounds(ATPortableTestContext& context);
bool ATTestAltirraConfigValidationRejectsInvalidFields(ATPortableTestContext& context);
bool ATTestAltirraConfigValidationRequiredText(ATPortableTestContext& context);
bool ATTestAltirraComputerEyesConfigPortable(ATPortableTestContext& context);
bool ATTestAltirraParFileWriterConfigPortable(ATPortableTestContext& context);
bool ATTestAltirraDeviceOptionsCorvus(ATPortableTestContext& context);
bool ATTestAltirraDeviceOptionsXEP80(ATPortableTestContext& context);
bool ATTestAltirraDeviceOptions815(ATPortableTestContext& context);
bool ATTestAltirraDeviceOptionsSIDE3(ATPortableTestContext& context);
bool ATTestAltirraDeviceOptionsVBXE(ATPortableTestContext& context);
bool ATTestAltirraGenericIntDropWriteMapping(ATPortableTestContext& context);
bool ATTestAltirraGenericSliderPropertyMapping(ATPortableTestContext& context);
bool ATTestAltirraGenericSliderDisplayOptions(ATPortableTestContext& context);
bool ATTestAltirraHappy810ConfigDefaultsAndRate(ATPortableTestContext& context);
bool ATTestAltirraHappy810ConfigNormalization(ATPortableTestContext& context);
bool ATTestAltirraGenericStringValidation(ATPortableTestContext& context);
bool ATTestAltirraGenericStringValidationNormalization(ATPortableTestContext& context);
bool ATTestAltirraDongleConfigDefaultsAndNormalization(ATPortableTestContext& context);
bool ATTestAltirraDongleConfigInvalidMappings(ATPortableTestContext& context);
bool ATTestAltirraDongleConfigPropertyTypes(ATPortableTestContext& context);
bool ATTestAltirraVeronicaConfigDefaultsAndVersion(ATPortableTestContext& context);
bool ATTestAltirraVeronicaConfigLegacyValues(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxConfigDefaultsAndSwitches(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxConfigSizesAndNormalization(ATPortableTestContext& context);
bool ATTestAltirraGenericIntPropertyMapping(ATPortableTestContext& context);
bool ATTestAltirraGenericIntMappingValidation(ATPortableTestContext& context);
bool ATTestAltirraGenericStringDropDownChoices(ATPortableTestContext& context);
bool ATTestAltirraGenericStringDropDownCustomText(ATPortableTestContext& context);
bool ATTestAltirraModemDefaultsAndBindings(ATPortableTestContext& context);
bool ATTestAltirraModemCustomAndNetworkModes(ATPortableTestContext& context);
bool ATTestAltirraModemPortAndRateNormalization(ATPortableTestContext& context);
bool ATTestAltirra1030VariantsAndTypedEmulation(ATPortableTestContext& context);
bool ATTestAltirra1400XLAndPocketModemOptions(ATPortableTestContext& context);
bool ATTestAltirraSX212TypedRatesAndEmulation(ATPortableTestContext& context);
bool ATTestAltirraMyIDE2ConfigVersions(ATPortableTestContext& context);
bool ATTestAltirraDiskDriveFullConfigIds(ATPortableTestContext& context);
bool ATTestAltirraKMKJZIDEConfig(ATPortableTestContext& context);
bool ATTestAltirraCovoxConfig(ATPortableTestContext& context);
bool ATTestAltirraKMKJZIDE2ConfigDefaultsAndBindings(ATPortableTestContext& context);
bool ATTestAltirraKMKJZIDE2ConfigNormalization(ATPortableTestContext& context);
bool ATTestAltirraATR8000ConfigDefaultsAndDrives(ATPortableTestContext& context);
bool ATTestAltirraATR8000ConfigSignalBindings(ATPortableTestContext& context);
bool ATTestAltirraPercomRFDConfig(ATPortableTestContext& context);
bool ATTestAltirraPercomATConfig(ATPortableTestContext& context);
bool ATTestAltirraPercomATSPDConfig(ATPortableTestContext& context);
bool ATTestAltirraGenericBoolPropertyMapping(ATPortableTestContext& context);
bool ATTestAltirraGenericDirectoryPathBinding(ATPortableTestContext& context);
bool ATTestAltirraAMDCConfigDefaultsAndSwitches(ATPortableTestContext& context);
bool ATTestAltirraAMDCConfigBindingsAndNormalization(ATPortableTestContext& context);
bool ATTestAltirraVirtFATConfigDirectoryAndRequiredPath(ATPortableTestContext& context);
bool ATTestAltirraQuickStateEmptyAndClear(ATPortableTestContext& context);
bool ATTestAltirraQuickStateRestoreAndBasic(ATPortableTestContext& context);
bool ATTestAltirraQuickStateReplaceRepeatAndIsolation(ATPortableTestContext& context);
bool ATTestAltirraQuickStateSaveFailurePreservesSlot(ATPortableTestContext& context);
bool ATTestAltirraQuickStatePreservesPauseState(ATPortableTestContext& context);
bool ATTestAltirraMouseInputGeometry(ATPortableTestContext& context);
bool ATTestAltirraMouseInputCaptureAndActiveMap(ATPortableTestContext& context);
bool ATTestAltirraMouseInputAbsoluteButtonsAndRelease(ATPortableTestContext& context);
bool ATTestAltirraMouseInputRelativeAndAlt(ATPortableTestContext& context);
bool ATTestAltirraMouseInputWheelFractions(ATPortableTestContext& context);
bool ATTestAltirraJoystickManagerAnalogSurvivesUnplug(ATPortableTestContext& context);
bool ATTestAltirraJoystickTransformDefaultsAndStick(ATPortableTestContext& context);
bool ATTestAltirraJoystickTransformTriggers(ATPortableTestContext& context);
bool ATTestAltirraJoystickTransformDirections(ATPortableTestContext& context);
bool ATTestAltirraJoystickManagerInitAndStableSlots(ATPortableTestContext& context);
bool ATTestAltirraJoystickManagerRouteAndUnplug(ATPortableTestContext& context);
bool ATTestAltirraJoystickManagerPreservesOtherInputs(ATPortableTestContext& context);
bool ATTestAltirraJoystickManagerTransformsAndActivity(ATPortableTestContext& context);
bool ATTestAltirraJoystickManagerCaptureAndTransientPoll(ATPortableTestContext& context);
bool ATTestAltirraJoystickManagerCaptureAxisAndPOV(ATPortableTestContext& context);
bool ATTestAltirraJoystickManagerLifecycle(ATPortableTestContext& context);
bool ATTestAltirraNetSerialConfigPortableDefaultsAndLimits(ATPortableTestContext& context);
bool ATTestAltirraNetSerialConfigPortableReadAndEdit(ATPortableTestContext& context);
bool ATTestAltirraNetSerialConfigPortableBoundaryValues(ATPortableTestContext& context);
bool ATTestAltirraAdapterConfig850(ATPortableTestContext& context);
bool ATTestAltirraAdapterConfig850FullBaudChoices(ATPortableTestContext& context);
bool ATTestAltirraAdapterConfigSoundBoard(ATPortableTestContext& context);
bool ATTestAltirraPipeSerialNameErrors(ATPortableTestContext& context);
bool ATTestAltirraPipeSerialRXTXAndFraming(ATPortableTestContext& context);
bool ATTestAltirraPipeSerialRingWrapAndReadReady(ATPortableTestContext& context);
bool ATTestAltirraPipeSerialFlushAndColdReset(ATPortableTestContext& context);
bool ATTestAltirraPipeSerialDisconnectReconnectAndRename(ATPortableTestContext& context);
bool ATTestAltirraPipeSerialCallbackRemoval(ATPortableTestContext& context);
bool ATTestAltirraPipeSerialRemoveWithPendingCallback(ATPortableTestContext& context);
bool ATTestAltirraPipeSerialRemoveFromReadReady(ATPortableTestContext& context);
bool ATTestAltirraPipeSerialFullRXBuffer(ATPortableTestContext& context);
bool ATTestAltirraPipeSerialRVerterSIOBridge(ATPortableTestContext& context);
bool ATTestAltirraCustomNetworkRestore(ATPortableTestContext& context);
bool ATTestAltirraCustomVMSegmentEndian(ATPortableTestContext& context);
bool ATTestAltirraPNGDecoderHeader(ATPortableTestContext& context);
bool ATTestAltirraPNGDecoderRGBPixels(ATPortableTestContext& context);
bool ATTestAltirraPNGDecoderInputErrors(ATPortableTestContext& context);
bool ATTestATVMCompilerArithmetic(ATPortableTestContext& context);
bool ATTestATVMCompilerControlFlow(ATPortableTestContext& context);
bool ATTestATVMCompilerExternalMethodDomainParameter(ATPortableTestContext& context);
bool ATTestIOAudioReaderDetectWAV(ATPortableTestContext& context);
bool ATTestIOAudioReaderDetectUnsupported(ATPortableTestContext& context);
bool ATTestAltirraCustomVMSegmentRanges(ATPortableTestContext& context);
bool ATTestAltirraCustomVMSegmentBulkOps(ATPortableTestContext& context);
bool ATTestAltirraCustomVMSegmentTranslate(ATPortableTestContext& context);
bool ATTestAltirraCustomVMSegmentReadOnly(ATPortableTestContext& context);
bool ATTestAltirraCustomVMImagePixelsAndClipping(ATPortableTestContext& context);
bool ATTestAltirraCustomVMImageBlt(ATPortableTestContext& context);
bool ATTestAltirraCustomVMImageExpand1(ATPortableTestContext& context);
bool ATTestAltirraCustomVMSoundParams(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceFactoryAndSettings(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceSegmentMemoryMapping(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceLifecycleEvents(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceFourByteInitialPattern(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceInvalidConfigRepairAndDetach(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceConsoleTargetsMachine(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceDeferredUICommand(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceCancelQueuedUICommand(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceIndependentUICommands(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceDuplicateUICommands(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceCancelOneUICommand(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceRestartUICommandThread(ATPortableTestContext& context);
bool ATTestAltirraCustomHardwareScriptedRegisters(ATPortableTestContext& context);
bool ATTestAltirraCustomHardwareVBlankCallback(ATPortableTestContext& context);
bool ATTestAltirraCustomNetworkPartialTransfers(ATPortableTestContext& context);
bool ATTestAltirraCustomNetworkNotifications(ATPortableTestContext& context);
bool ATTestAltirraCustomNetworkReconnect(ATPortableTestContext& context);
bool ATTestAltirraCustomNetworkFailedCreation(ATPortableTestContext& context);
bool ATTestAltirraCustomNetworkFailedConnection(ATPortableTestContext& context);
bool ATTestAltirraCustomNetworkShutdown(ATPortableTestContext& context);
bool ATTestAltirraCustomNetworkShutdownWaiters(ATPortableTestContext& context);
bool ATTestAltirraCustomNetworkShutdownFromNotification(ATPortableTestContext& context);
bool ATTestAltirraCustomNetworkNativeTransfer(ATPortableTestContext& context);
bool ATTestAltirraCustomNetworkNativeReconnect(ATPortableTestContext& context);
bool ATTestDevicesNetSerialLoopbackTransferAndFraming(ATPortableTestContext& context);
bool ATTestDevicesNetSerialConnectModeBidirectionalAndBaudZero(ATPortableTestContext& context);
bool ATTestDevicesNetSerialFlushResetAndShutdownCallbacks(ATPortableTestContext& context);
bool ATTestDevicesNetSerialRemovalWithPendingSocketClose(ATPortableTestContext& context);
bool ATTestAltirraVideoGeneratorFrameContract(ATPortableTestContext& context);
bool ATTestAltirraComputerEyesBrightnessSettings(ATPortableTestContext& context);
bool ATTestAltirraComputerEyesInitialPIAOutputState(ATPortableTestContext& context);
bool ATTestAltirraComputerEyesTimedAcquisitionAndLiveBrightness(ATPortableTestContext& context);
bool ATTestAltirraComputerEyesDetachShutdownAndReinit(ATPortableTestContext& context);
bool ATTestAltirraComputerEyesExactTimingAndReset(ATPortableTestContext& context);
bool ATTestAltirraComputerEyesFullMachine6502(ATPortableTestContext& context);
bool ATTestAltirraSuperSALTFactoryAndLifecycle(ATPortableTestContext& context);
bool ATTestAltirraSuperSALTGPIOBusMux(ATPortableTestContext& context);
bool ATTestAltirraSuperSALTADCVoltages(ATPortableTestContext& context);
bool ATTestAltirraSuperSALTPotsAndMotor(ATPortableTestContext& context);
bool ATTestAltirraSuperSALTControlLinesAndRemoval(ATPortableTestContext& context);
bool ATTestAltirraSuperSALTSerialGenerator(ATPortableTestContext& context);
bool ATTestAltirraSuperSALTSerialLoopback(ATPortableTestContext& context);
bool ATTestAltirraSuperSALTAudioMixing(ATPortableTestContext& context);
bool ATTestAltirraSuperSALTReinitClockNotification(ATPortableTestContext& context);
bool ATTestAltirraSuperSALTFullMachine6502(ATPortableTestContext& context);
bool ATTestLibraryDiskDriveFactoryAndSettings(ATPortableTestContext& context);
bool ATTestLibraryDiskDriveReadAndWrite(ATPortableTestContext& context);
bool ATTestLibraryDiskDriveReadOnlyAndBounds(ATPortableTestContext& context);
bool ATTestLibraryDiskDriveWritePERCOMRoundTrip(ATPortableTestContext& context);
bool ATTestLibraryDiskDriveEmptyPathUnmount(ATPortableTestContext& context);
bool ATTestLibraryDiskDriveDefaultEmptyImage(ATPortableTestContext& context);
bool ATTestLibraryDiskDriveEmptyWritableSettings(ATPortableTestContext& context);
bool ATTestLibraryDiskDriveAcceleratedShortWrite(ATPortableTestContext& context);
bool ATTestLibraryDiskDriveFullOSSIORoundTrip(ATPortableTestContext& context);
bool ATTestLibraryDiskDriveSectorSizesAndWriteVerify(ATPortableTestContext& context);
bool ATTestLibraryDiskDriveShortPERCOMPreservesState(ATPortableTestContext& context);
bool ATTestLibraryDiskDriveBadChecksumDoesNotWrite(ATPortableTestContext& context);
bool ATTestLibraryDiskDriveMediaChangeDuringWrite(ATPortableTestContext& context);
bool ATTestLibraryVFATFactoryGeometryAndBPB(ATPortableTestContext& context);
bool ATTestLibraryVFATDirectoryFATAndFileData(ATPortableTestContext& context);
bool ATTestLibraryVFATMirrorsBackupAndSerial(ATPortableTestContext& context);
bool ATTestLibraryVFATFreeClusterAccounting(ATPortableTestContext& context);
bool ATTestLibraryVFATEmptyAndZeroLength(ATPortableTestContext& context);
bool ATTestLibraryVFATUnrepresentableFileSize(ATPortableTestContext& context);
bool ATTestLibraryVFATZeroLengthInterleaving(ATPortableTestContext& context);
bool ATTestLibraryVFATMultiClusterAndLargeRoot(ATPortableTestContext& context);
bool ATTestLibraryVFATRootCapacity(ATPortableTestContext& context);
bool ATTestLibraryVFATLongNamesUnicode(ATPortableTestContext& context);
bool ATTestLibraryVFATReadOnlyAndBounds(ATPortableTestContext& context);
bool ATTestLibraryVFATDynamicRescanAndLifecycle(ATPortableTestContext& context);
bool ATTestDevicesMultiplexerSettings(ATPortableTestContext& context);
bool ATTestDevicesMultiplexerRealCCTLVIA(ATPortableTestContext& context);
bool ATTestDevicesMultiplexerFullMachine6502(ATPortableTestContext& context);
bool ATTestDevicesMultiplexerHostRejectsInvalidSIODeviceId(ATPortableTestContext& context);
bool ATTestDevicesMultiplexerRemoveWithPendingSocketCallbacks(ATPortableTestContext& context);
bool ATTestAltirraXEP80FactoryAndSettings(ATPortableTestContext& context);
bool ATTestAltirraXEP80VideoOutputResetContract(ATPortableTestContext& context);
bool ATTestAltirraXEP80PIATextAndReset(ATPortableTestContext& context);
bool ATTestAltirraXEP80PortFourRouting(ATPortableTestContext& context);
bool ATTestAltirraSerialSplitterDetachFlushAndSettings(ATPortableTestContext& context);
bool ATTestAltirraDebuggerAccessBreakpoint(ATPortableTestContext& context);
bool ATTestAltirraDebuggerConditionalBreakpoint(ATPortableTestContext& context);
bool ATTestAltirraDebuggerOneShot(ATPortableTestContext& context);
bool ATTestAltirraDebuggerStepInto(ATPortableTestContext& context);
bool ATTestAltirraDebuggerStepOver(ATPortableTestContext& context);
bool ATTestAltirraDebuggerStepOut(ATPortableTestContext& context);
bool ATTestAltirraDebuggerRunCycles(ATPortableTestContext& context);
bool ATTestAltirraDebuggerInvalidInput(ATPortableTestContext& context);
bool ATTestAltirraDebuggerCancellation(ATPortableTestContext& context);
bool ATTestAltirraDebuggerTwoMachines(ATPortableTestContext& context);
bool ATTestAltirraDebuggerReturnedContext(ATPortableTestContext& context);
bool ATTestAltirraDebuggerNestedSessions(ATPortableTestContext& context);
bool ATTestAltirraDebuggerReleaseDuringOutput(ATPortableTestContext& context);
bool ATTestAltirraDebuggerDeferredDetach(ATPortableTestContext& context);
bool ATTestAltirraDebuggerDestructorUnregister(ATPortableTestContext& context);
bool ATTestAltirraDebuggerClients(ATPortableTestContext& context);
bool ATTestAltirraExpressionInversion(ATPortableTestContext& context);
bool ATTestAltirraExpressionExtractConditions(ATPortableTestContext& context);
bool ATTestAltirraExpressionProductionCPU(ATPortableTestContext& context);
bool ATTestAltirraExpressionProductionMachine(ATPortableTestContext& context);
bool ATTestAltirraUIHeldInputFormatting(ATPortableTestContext& context);
bool ATTestAltirraUICounterFormatting(ATPortableTestContext& context);
bool ATTestAltirraPaletteConfigHandlers(ATPortableTestContext& context);
bool ATTestAltirraPaletteConfigLive(ATPortableTestContext& context);
bool ATTestAltirraSimulatorConstruction(ATPortableTestContext& context);
bool ATTestAltirraSimulatorBootPAL(ATPortableTestContext& context);
bool ATTestAltirraSimulatorKeyboardBASIC(ATPortableTestContext& context);
bool ATTestAltirraSimulatorPauseResume(ATPortableTestContext& context);
bool ATTestAltirraSimulatorPowerOnDelay(ATPortableTestContext& context);
bool ATTestAltirraSimulatorROMMapping(ATPortableTestContext& context);
bool ATTestAltirraSimulatorSnapshot(ATPortableTestContext& context);
bool ATTestAltirraSimulatorDiskOwner(ATPortableTestContext& context);
bool ATTestAltirraSimulatorProgramLoad(ATPortableTestContext& context);
bool ATTestAltirraSimulatorProgramConflict(ATPortableTestContext& context);
bool ATTestAltirraSimulatorTracing(ATPortableTestContext& context);
bool ATTestAltirraSimulatorVerifier(ATPortableTestContext& context);
bool ATTestAltirraSimulatorAudioMonitors(ATPortableTestContext& context);
bool ATTestAltirraSimulatorRewind(ATPortableTestContext& context);
bool ATTestAltirraSimulatorHostValidation(ATPortableTestContext& context);
bool ATTestAltirraSimulatorServices(ATPortableTestContext& context);
bool ATTestAltirraSimulatorBootXL(ATPortableTestContext& context);
bool ATTestAltirraUIAudioStatusInvalidRate(ATPortableTestContext& context);
bool ATTestAltirraUIAudioPokeyDividers(ATPortableTestContext& context);
bool ATTestAltirraUIAudioPokeyClocks(ATPortableTestContext& context);
bool ATTestAltirraUIAudioPokeyModes(ATPortableTestContext& context);
bool ATTestAltirraUIAudioPokeyMasks(ATPortableTestContext& context);
bool ATTestAltirraUIAudioPokeyWaveformBounds(ATPortableTestContext& context);
bool ATTestAltirraUIAudioPokeyWaveformOrder(ATPortableTestContext& context);
bool ATTestAltirraUIAudioPokeyPoints(ATPortableTestContext& context);
bool ATTestAltirraUIAudioPokeyActual(ATPortableTestContext& context);
bool ATTestAltirraUIAudioPokeyDetached(ATPortableTestContext& context);
bool ATTestAltirraUIAudioSIDRegisters(ATPortableTestContext& context);
bool ATTestAltirraUIAudioSIDEnvelopes(ATPortableTestContext& context);
bool ATTestAltirraUIAudioSIDActual(ATPortableTestContext& context);
bool ATTestAltirraUIAudioScopeRates(ATPortableTestContext& context);
bool ATTestAltirraUIAudioScopeLifecycle(ATPortableTestContext& context);
bool ATTestAltirraUIAudioScopeActual(ATPortableTestContext& context);
bool ATTestAltirraUIAudioScopeStereoWait(ATPortableTestContext& context);
bool ATTestAltirraUIAudioScopeDownsample(ATPortableTestContext& context);
bool ATTestAltirraUIAudioScopeWidths(ATPortableTestContext& context);
bool ATTestAltirraUIAudioScopeSharedMonitor(ATPortableTestContext& context);
bool ATTestAltirraUIAudioScopeRebind(ATPortableTestContext& context);
bool ATTestAltirraUIAudioScopeRateChange(ATPortableTestContext& context);
bool ATTestAltirraUIAudioScopeDetached(ATPortableTestContext& context);
bool ATTestAltirraUIAudioScopeInvalidBuffer(ATPortableTestContext& context);
bool ATTestAltirraUIAudioScopePoints(ATPortableTestContext& context);
bool ATTestAltirraUIAudioScopePublisher(ATPortableTestContext& context);
bool ATTestAltirraUIStatusDiskColors(ATPortableTestContext& context);
bool ATTestAltirraUIStatusFlagHolds(ATPortableTestContext& context);
bool ATTestAltirraUIStatusPulse(ATPortableTestContext& context);
bool ATTestAltirraUIStatusHoldCancellation(ATPortableTestContext& context);
bool ATTestAltirraUIStatusInvalidIndices(ATPortableTestContext& context);
bool ATTestAltirraUIStatusDiskErrors(ATPortableTestContext& context);
bool ATTestAltirraUIStatusDiskSegments(ATPortableTestContext& context);
bool ATTestAltirraUIStatusHostActivity(ATPortableTestContext& context);
bool ATTestAltirraUIStatusPCLink(ATPortableTestContext& context);
bool ATTestAltirraUIStatusIDE(ATPortableTestContext& context);
bool ATTestAltirraUIStatusFlashAndCartridge(ATPortableTestContext& context);
bool ATTestAltirraUIStatusCassetteFormatting(ATPortableTestContext& context);
bool ATTestAltirraUIStatusCassetteTail(ATPortableTestContext& context);
bool ATTestAltirraUIStatusRecording(ATPortableTestContext& context);
bool ATTestAltirraUIStatusRecordingPause(ATPortableTestContext& context);
bool ATTestAltirraUIStatusNumericLimits(ATPortableTestContext& context);
bool ATTestAltirraUIStatusMessagePriority(ATPortableTestContext& context);
bool ATTestAltirraUIStatusMessageExpiry(ATPortableTestContext& context);
bool ATTestAltirraUIStatusErrorSources(ATPortableTestContext& context);
bool ATTestAltirraUIStatusErrorCapacity(ATPortableTestContext& context);
bool ATTestAltirraUIStatusClockWrap(ATPortableTestContext& context);
bool ATTestAltirraUIStatusPollDoesNotAdvance(ATPortableTestContext& context);
bool ATTestAltirraUIStatusDiskInterface(ATPortableTestContext& context);
bool ATTestAltirraSettingsMachineHardwareWriteFormat(ATPortableTestContext& context);
bool ATTestAltirraSettingsMachineHardwareRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraSettingsMachineVideoEncodings(ATPortableTestContext& context);
bool ATTestAltirraSettingsMachineDefaultsAndInvalidEnums(ATPortableTestContext& context);
bool ATTestAltirraSettingsMachineCPUAndMemoryOptions(ATPortableTestContext& context);
bool ATTestAltirraSettingsMachineFirmwareInternalReferences(ATPortableTestContext& context);
bool ATTestAltirraSettingsMachineFirmwareCustomAndFallback(ATPortableTestContext& context);
bool ATTestAltirraSettingsMachineFirmwareEmptyAndWrongKind(ATPortableTestContext& context);
bool ATTestAltirraSettingsMachineStartupWriteAndRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraSettingsMachineStartupMissingPreservesCurrent(ATPortableTestContext& context);
bool ATTestAltirraSettingsMachineNoImplicitReset(ATPortableTestContext& context);
bool ATTestAltirraSettingsMachineLoadedROMProfileRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraSettingsMachineProfileInheritance(ATPortableTestContext& context);
bool ATTestAltirraSettingsColorDefaultColorSettings(ATPortableTestContext& context);
bool ATTestAltirraSettingsColorRawRegistryFormat(ATPortableTestContext& context);
bool ATTestAltirraSettingsColorCustomRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraSettingsColorPresetAndInvalidTag(ATPortableTestContext& context);
bool ATTestAltirraSettingsColorMissingAndEmptyPresetTags(ATPortableTestContext& context);
bool ATTestAltirraSettingsColorMissingHueAndNonFiniteFallback(ATPortableTestContext& context);
bool ATTestAltirraSettingsColorSeparatePALSetting(ATPortableTestContext& context);
bool ATTestAltirraSettingsProfileChoicesVisibleDefault(ATPortableTestContext& context);
bool ATTestAltirraSettingsProfileChoicesFilteringAndOrder(ATPortableTestContext& context);
bool ATTestAltirraSettingsProfileChoicesOwnedSnapshotAndRefresh(ATPortableTestContext& context);
bool ATTestAltirraSettingsProfileChoicesReuseAndNoMutation(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputMapsNestedSortedAndTail(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputMapsRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputMapsStopsAtFirstGap(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputMapsEmptyAndMalformedDefaults(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputMapsReloadReleasesOldActivity(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputMapsDefinitionsBeforeSelections(ATPortableTestContext& context);
bool ATTestAltirraSettingsDevicesRealTreeReplacement(ATPortableTestContext& context);
bool ATTestAltirraSettingsDevicesMissingAndMalformedJSON(ATPortableTestContext& context);
bool ATTestAltirraSettingsDevicesDiskBroadcast(ATPortableTestContext& context);
bool ATTestAltirraSettingsDevicesDiskMissingAndInvalidDefaults(ATPortableTestContext& context);
bool ATTestAltirraSettingsMediaDiskWriteFormatAndSlots(ATPortableTestContext& context);
bool ATTestAltirraSettingsMediaDiskModeLoadAndDisable(ATPortableTestContext& context);
bool ATTestAltirraSettingsMediaDiskInvalidModePreservesMounted(ATPortableTestContext& context);
bool ATTestAltirraSettingsMediaDiskATRRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraSettingsMediaWildcardAndClientGate(ATPortableTestContext& context);
bool ATTestAltirraSettingsMediaClientOnlySave(ATPortableTestContext& context);
bool ATTestAltirraSettingsMediaSDFSWildcard(ATPortableTestContext& context);
bool ATTestAltirraSettingsMediaCartridgePathsAndModes(ATPortableTestContext& context);
bool ATTestAltirraSettingsMediaSpecialCartridges(ATPortableTestContext& context);
bool ATTestAltirraSettingsMedia5200DefaultFallback(ATPortableTestContext& context);
bool ATTestAltirraSettingsMediaCassettePersistence(ATPortableTestContext& context);
bool ATTestAltirraSettingsMediaReadFailureAndNoReset(ATPortableTestContext& context);
bool ATTestAltirraSettingsAccelerationWriteFormat(ATPortableTestContext& context);
bool ATTestAltirraSettingsAccelerationCassetteRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraSettingsAccelerationMissingKeyDefaults(ATPortableTestContext& context);
bool ATTestAltirraSettingsAccelerationInvalidEnumFallback(ATPortableTestContext& context);
bool ATTestAltirraSettingsAccelerationVirtualScreenAndUIOrder(ATPortableTestContext& context);
bool ATTestAltirraSettingsAccelerationDevicePatchRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraSettingsAccelerationRequiresUIHostAndDoesNotReset(ATPortableTestContext& context);
bool ATTestAltirraSettingsDebuggingSavedFields(ATPortableTestContext& context);
bool ATTestAltirraSettingsDebuggingRoundTripAndSyncOrder(ATPortableTestContext& context);
bool ATTestAltirraSettingsDebuggingMissingAndInvalidDefaults(ATPortableTestContext& context);
bool ATTestAltirraSettingsDebuggingNoDebuggerReadAndWrite(ATPortableTestContext& context);
bool ATTestAltirraSettingsDebuggingNoImplicitReset(ATPortableTestContext& context);
bool ATTestAltirraSettingsDebuggingHistorySyncBothDirections(ATPortableTestContext& context);
bool ATTestAltirraSettingsSoundWriteUsesRegistryContract(ATPortableTestContext& context);
bool ATTestAltirraSettingsSoundRoundTripRealState(ATPortableTestContext& context);
bool ATTestAltirraSettingsSoundMissingValueDefaults(ATPortableTestContext& context);
bool ATTestAltirraSettingsSoundVolumeFallback(ATPortableTestContext& context);
bool ATTestAltirraSettingsSoundEnumAndNumericSettings(ATPortableTestContext& context);
bool ATTestAltirraSettingsSoundDriveBroadcast(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputDefaultsPreserveLiveValues(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputWriteRegistryFormat(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputReadValuesAndRebuildOrder(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputInvalidKeyboardMapIsIgnored(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputInvalidEnumsUseOriginalFallbacks(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputNonfiniteTransformPowersUseManagerNormalization(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputSelectionsUseHardwareDefault(ATPortableTestContext& context);
bool ATTestAltirraSettingsInputHostPreflightIsTransactional(ATPortableTestContext& context);
bool ATTestAltirraSettingsViewWriteFormat(ATPortableTestContext& context);
bool ATTestAltirraSettingsViewReadRoundTripAndOrder(ATPortableTestContext& context);
bool ATTestAltirraSettingsViewMissingAndInvalidDefaults(ATPortableTestContext& context);
bool ATTestAltirraSettingsViewFloatFallbackAndClamps(ATPortableTestContext& context);
bool ATTestAltirraSettingsViewRequiresCompleteHost(ATPortableTestContext& context);
bool ATTestAltirraSettingsViewResizeOrderingAndNoReset(ATPortableTestContext& context);
bool ATTestAltirraSettingsSessionSpeedStorageAndRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraSettingsSessionSpeedDefaultsAndInvalidEnum(ATPortableTestContext& context);
bool ATTestAltirraSettingsSessionEnvironmentStorage(ATPortableTestContext& context);
bool ATTestAltirraSettingsSessionEnvironmentLoadAndMasks(ATPortableTestContext& context);
bool ATTestAltirraSettingsSessionBootStorageAndRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraSettingsSessionBootMergeAndFallbacks(ATPortableTestContext& context);
bool ATTestAltirraSettingsSessionFullscreenDirectionAndDefault(ATPortableTestContext& context);
bool ATTestAltirraSettingsSessionCallbackValidation(ATPortableTestContext& context);
bool ATTestAltirraSettingsSessionNoImplicitReset(ATPortableTestContext& context);
bool ATTestAltirraSpeedTimingAllStandardModeCombinations(ATPortableTestContext& context);
bool ATTestAltirraSpeedTimingModifierSlowAndTurboOrder(ATPortableTestContext& context);
bool ATTestAltirraSpeedTimingModifierRateClamps(ATPortableTestContext& context);
bool ATTestAltirraSpeedTimingFloatTablePrecision(ATPortableTestContext& context);
bool ATTestAltirraSpeedTimingNonfiniteModifierBehavior(ATPortableTestContext& context);
bool ATTestAltirraSpeedTimingNonfiniteSlowScaleAndDeterminism(ATPortableTestContext& context);
bool ATTestAltirraSpeedTimingUnknownStandardFallback(ATPortableTestContext& context);
bool ATTestAltirraWindowCaptionGrammar(ATPortableTestContext& context);
bool ATTestAltirraWindowCaptionConditionalRopes(ATPortableTestContext& context);
bool ATTestAltirraWindowCaptionInterpolation(ATPortableTestContext& context);
bool ATTestAltirraWindowCaptionInvalidAndErrorPositions(ATPortableTestContext& context);
bool ATTestAltirraWindowCaptionLiteralAndBranchLimits(ATPortableTestContext& context);
bool ATTestAltirraWindowCaptionDefaultsAndFallback(ATPortableTestContext& context);
bool ATTestAltirraWindowCaptionHostServices(ATPortableTestContext& context);
bool ATTestAltirraWindowCaptionRealSimulatorMetadata(ATPortableTestContext& context);
bool ATTestAltirraWindowCaptionPeriodicAndSuppression(ATPortableTestContext& context);
bool ATTestAltirraWindowCaptionNoSimulationMutation(ATPortableTestContext& context);
bool ATTestAltirraUIActivityInactivePausesRealMachine(ATPortableTestContext& context);
bool ATTestAltirraUIActivityDisabledAllowsInactiveProgress(ATPortableTestContext& context);
bool ATTestAltirraUIActivityTransitionsResumeWithoutReset(ATPortableTestContext& context);
bool ATTestAltirraUIActivityPreservesManualAndDebuggerStops(ATPortableTestContext& context);
bool ATTestAltirraPowerOnDelayAssignmentIsNonDestructive(ATPortableTestContext& context);
bool ATTestAltirraPowerOnDelayPreservesDebuggerStop(ATPortableTestContext& context);
bool ATTestAltirraPowerOnDelayExactNTSCThreshold(ATPortableTestContext& context);
bool ATTestAltirraPowerOnDelayExactPALThreshold(ATPortableTestContext& context);
bool ATTestAltirraPowerOnDelayAutoNoneAndComputerOnlyReset(ATPortableTestContext& context);
bool ATTestAltirraPowerOnDelayChangeAppliesOnNextColdReset(ATPortableTestContext& context);
bool ATTestAltirraMenuDefinitionPortableTopLevelOrder(ATPortableTestContext& context);
bool ATTestAltirraMenuDefinitionPortableFileAndSystemCommands(ATPortableTestContext& context);
bool ATTestAltirraMenuDefinitionPortableDynamicIdentityAndSeparators(ATPortableTestContext& context);
bool ATTestAltirraMenuDefinitionPortableWindowsNewlinesAndMnemonics(ATPortableTestContext& context);
bool ATTestAltirraMenuDefinitionPortableRejectsInvalidIndentation(ATPortableTestContext& context);
bool ATTestAltirraMenuDefinitionPortableRejectsMalformedBracesAndSpecials(ATPortableTestContext& context);
bool ATTestAltirraBootStorageDefaultMatchesSettingsSession(ATPortableTestContext& context);
bool ATTestAltirraBootStorageDirtyMaskSelectionAndFormatting(ATPortableTestContext& context);
bool ATTestAltirraBootStorageReplacementPromptIgnoresUnselectedDirtySlots(ATPortableTestContext& context);
bool ATTestAltirraBootStoragePromptPreservesMachine(ATPortableTestContext& context);
bool ATTestAltirraBootStorageUnloadMaskPreservesOtherMedia(ATPortableTestContext& context);
bool ATTestAltirraBootStorageZeroMaskStillUnloadsProgramOnly(ATPortableTestContext& context);
bool ATTestAltirraUIResetPolicyConfiguredDefault(ATPortableTestContext& context);
bool ATTestAltirraUIResetPolicyFlagUpdatesPreserveUnrelatedBits(ATPortableTestContext& context);
bool ATTestAltirraUIResetPolicyEnabledAtColdResetTickZero(ATPortableTestContext& context);
bool ATTestAltirraUIResetPolicyEnabledAfterRealMachineTicks(ATPortableTestContext& context);
bool ATTestAltirraUIResetPolicyForcedResetIgnoresAutoFlags(ATPortableTestContext& context);
bool ATTestAltirraUIResetPolicyCoreSettersDoNotImplicitlyReset(ATPortableTestContext& context);
bool ATTestAltirraBootSeedEditBoundaries(ATPortableTestContext& context);
bool ATTestAltirraBootSeedEditRejectsWithoutMutation(ATPortableTestContext& context);
bool ATTestAltirraBootSeedCaptions(ATPortableTestContext& context);
bool ATTestAltirraBootLockedSeedAppliesOnColdReset(ATPortableTestContext& context);
bool ATTestAltirraBootDefaultsAndSettingsRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraDisplayFrameAllStretchModes(ATPortableTestContext& context);
bool ATTestAltirraDisplayFrameSmallScaleSnapZoomAndPan(ATPortableTestContext& context);
bool ATTestAltirraDisplayFrameInvalidGeometry(ATPortableTestContext& context);
bool ATTestAltirraDisplayFilterCycleAndModes(ATPortableTestContext& context);
bool ATTestAltirraDisplayFilterSharpnessAndArtifacting(ATPortableTestContext& context);
bool ATTestAltirraDisplayPanDragSignedAndScaled(ATPortableTestContext& context);
bool ATTestAltirraDisplayZoomWindowsCurveAndPanCompensation(ATPortableTestContext& context);
bool ATTestAltirraDisplayZoomRepeatedAndClamped(ATPortableTestContext& context);
bool ATTestAltirraDisplayPanZoomEmptyAndInvalidInputs(ATPortableTestContext& context);
bool ATTestAltirraLightPenCalibrationPromptsAndReferenceStep(ATPortableTestContext& context);
bool ATTestAltirraLightPenCalibrationBothTriggerPhases(ATPortableTestContext& context);
bool ATTestAltirraLightPenCalibrationSignedCorrection(ATPortableTestContext& context);
bool ATTestAltirraLightPenCalibrationRejectsOverflowingCorrection(ATPortableTestContext& context);
bool ATTestAltirraLightPenCalibrationCompleteIsTerminal(ATPortableTestContext& context);
bool ATTestAltirraLightPenSettingsParserSigned32Boundaries(ATPortableTestContext& context);
bool ATTestAltirraLightPenSettingsParserRejectsAtomically(ATPortableTestContext& context);
bool ATTestAltirraLightPenSettingsSnapshotAndAtomicApply(ATPortableTestContext& context);
bool ATTestAltirraLightPenNoiseModeLabels(ATPortableTestContext& context);
bool ATTestAltirraLightPenSettingsExchangeRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraLightPenSettingsExchangeMalformedNoiseFallback(ATPortableTestContext& context);
bool ATTestAltirraFullscreenHiddenRequestsAreDeferred(ATPortableTestContext& context);
bool ATTestAltirraFullscreenDuplicateRequestsAreNoOps(ATPortableTestContext& context);
bool ATTestAltirraFullscreenCoalescesAndReversesInFlightRequest(ATPortableTestContext& context);
bool ATTestAltirraFullscreenExternalWillAndDidAdoptNativeState(ATPortableTestContext& context);
bool ATTestAltirraFullscreenFailurePinsActualUntilExplicitRetry(ATPortableTestContext& context);
bool ATTestAltirraFullscreenInstancesAreIndependent(ATPortableTestContext& context);
bool ATTestAltirraKeyboardLayoutDefaultsAndValidation(ATPortableTestContext& context);
bool ATTestAltirraKeyboardLayoutNaturalAndRawMaps(ATPortableTestContext& context);
bool ATTestAltirraKeyboardLayoutArrowModifierModes(ATPortableTestContext& context);
bool ATTestAltirraKeyboardLayoutFunctionConsoleBreakAndKeypadMappings(ATPortableTestContext& context);
bool ATTestAltirraKeyboardLayoutPackedFormatAndScanCodeBounds(ATPortableTestContext& context);
bool ATTestAltirraKeyboardLayoutCustomMapSortingAndDuplicates(ATPortableTestContext& context);
bool ATTestAltirraKeyboardLayoutLookupBoundaries(ATPortableTestContext& context);
bool ATTestAltirraKeyboardLayoutInstancesAreIndependent(ATPortableTestContext& context);
bool ATTestAltirraKeyboardSettingsExactEncodingAndRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraKeyboardSettingsDefaultsAndMalformedEnums(ATPortableTestContext& context);
bool ATTestAltirraKeyboardSettingsBinaryLimitsAndEmptyClear(ATPortableTestContext& context);
bool ATTestAltirraKeyboardSettingsMissingHostIsRejectedBeforeMutation(ATPortableTestContext& context);
bool ATTestDitaAccelFormatResetsOutputAndFormatsPlainKeys(ATPortableTestContext& context);
bool ATTestDitaAccelFormatOrdersModifiersAndKeepsUnknownPrefixes(ATPortableTestContext& context);
bool ATTestDitaAccelFormatFormatsEveryModifierCombination(ATPortableTestContext& context);
bool ATTestDitaAccelFormatPrefixesKeyUp(ATPortableTestContext& context);
bool ATTestDitaAccelFormatCookedIgnoresModifiersAndQuotesText(ATPortableTestContext& context);
bool ATTestDitaAccelFormatCookedControlCharacterNames(ATPortableTestContext& context);
bool ATTestDitaAccelFormatUsesBmpCodeUnitAndResetsBetweenCalls(ATPortableTestContext& context);
bool ATTestDitaAccelFormatEmptyResolverPreservesStructuralOutput(ATPortableTestContext& context);
bool ATTestDitaAccelFormatPassesVirtualKeysAndFlagsToResolver(ATPortableTestContext& context);
bool ATTestATNativeUIAccelEditModelBindSnapshotsAliasedArguments(ATPortableTestContext& context);
bool ATTestATNativeUIAccelEditModelOwnsCatalogAndBindings(ATPortableTestContext& context);
bool ATTestATNativeUIAccelEditModelWildcardFilterSortedIndices(ATPortableTestContext& context);
bool ATTestATNativeUIAccelEditModelLoadCopyRoundTripAndAtomicCounts(ATPortableTestContext& context);
bool ATTestATNativeUIAccelEditModelSortAxesRotationAndDirections(ATPortableTestContext& context);
bool ATTestATNativeUIAccelEditModelConflictEqualityAcrossContexts(ATPortableTestContext& context);
bool ATTestATNativeUIAccelEditModelBindRejectsEmptyAndFallsBackContext(ATPortableTestContext& context);
bool ATTestATNativeUIAccelEditModelRemoveAndTableStagingIsolation(ATPortableTestContext& context);
bool ATTestATNativeUIAccelEditModelLoadInvalidIsAtomic(ATPortableTestContext& context);
bool ATTestNativeUIProgressParentNestedScopesRestoreInLifoOrder(ATPortableTestContext& context);
bool ATTestNativeUIProgressParentNullAndExceptionRestore(ATPortableTestContext& context);
bool ATTestCoreProgressHandlerGetterAndExactForwarding(ATPortableTestContext& context);
bool ATTestCoreProgressRAIIEndsExactlyOnce(ATPortableTestContext& context);
bool ATTestCoreProgressNullHandlerIsSafeAndGetterReflectsNull(ATPortableTestContext& context);
bool ATTestCoreRunTaskHandledAndFallbackExecuteOnce(ATPortableTestContext& context);
bool ATTestCoreRunTaskHandledCancellationDoesNotFallback(ATPortableTestContext& context);
bool ATTestCoreRunTaskFallbackSwallowsCancellationAndPropagatesVisibleErrors(ATPortableTestContext& context);
bool ATTestAltirraUIProgressStateRangeClampAndFormatting(ATPortableTestContext& context);
bool ATTestAltirraUIProgressStateTickWrapStatusAndCancellation(ATPortableTestContext& context);
bool ATTestAltirraUIProgressTaskSnapshotAndCallbackCoalescing(ATPortableTestContext& context);
bool ATTestAltirraUIProgressTaskFormattedVRequestAndCancellation(ATPortableTestContext& context);
bool ATTestAltirraUIProgressTaskConcurrentUpdates(ATPortableTestContext& context);
bool ATTestAltirraUIProgressPositionMapping(ATPortableTestContext& context);
bool ATTestNativeUIPostedCallsFIFOAndOwnedCaptures(ATPortableTestContext& context);
bool ATTestNativeUIPostedCallsEmptyLeavesOutputUntouched(ATPortableTestContext& context);
bool ATTestNativeUIPostedCallsReleasePriorCaptureOutsideLock(ATPortableTestContext& context);
bool ATTestNativeUIPostedCallsExceptionAndReentrantEnqueue(ATPortableTestContext& context);
bool ATTestNativeUIPostedCallsConcurrentProducersDrainExactlyOnceInOrder(ATPortableTestContext& context);
bool ATTestAltirraUICommandCatalogSortedUniqueAndStable(ATPortableTestContext& context);
bool ATTestAltirraUICommandCatalogContainsEveryDefaultAcceleratorCommand(ATPortableTestContext& context);
bool ATTestAltirraUICommandCatalogIncludesRegisteredAndHiddenCommands(ATPortableTestContext& context);
bool ATTestAltirraUICommandCatalogContainsAllNamespaces(ATPortableTestContext& context);
bool ATTestDitaAccelTableOwnsAndCopiesCommands(ATPortableTestContext& context);
bool ATTestDitaAccelTableAddRangeOrderingAndFirstMatch(ATPortableTestContext& context);
bool ATTestDitaAccelTableDistinguishesModifierBits(ATPortableTestContext& context);
bool ATTestDitaAccelTableRemoveBoundsAndSwap(ATPortableTestContext& context);
bool ATTestDitaAccelTableSaveWritesExactDeltaAndPreservesUnrelatedValues(ATPortableTestContext& context);
bool ATTestDitaAccelTableSaveDeleteUsesEnumeratedValueName(ATPortableTestContext& context);
bool ATTestDitaAccelTableLoadOverridesSuppressBaseAndPreserveUnknownCommands(ATPortableTestContext& context);
bool ATTestDitaAccelTableLoadSaveReloadPreservesOverridesAndNewDefaults(ATPortableTestContext& context);
bool ATTestDitaAccelTableLoadNameParsingAndWrongValueTypes(ATPortableTestContext& context);
bool ATTestAltirraKeyboardAcceleratorsPortableExactDefaultTablesAndOrder(ATPortableTestContext& context);
bool ATTestAltirraKeyboardAcceleratorsPortableResetIsIdempotent(ATPortableTestContext& context);
bool ATTestAltirraKeyboardAcceleratorsPortableInstancesAreIndependent(ATPortableTestContext& context);
bool ATTestAltirraKeyboardAcceleratorsPortableOverridesAndClears(ATPortableTestContext& context);
bool ATTestAltirraKeyboardAcceleratorsPortableContextFallbackAndPriority(ATPortableTestContext& context);
bool ATTestAltirraKeyboardAcceleratorsPortableModifierBits(ATPortableTestContext& context);
bool ATTestAltirraKeyboardAcceleratorsPortableKeyUpConsumesBeforeGlobalFallback(ATPortableTestContext& context);
bool ATTestAltirraKeyboardAcceleratorsPortableConflictOrderAndFallback(ATPortableTestContext& context);
bool ATTestAltirraKeyboardAcceleratorsPortableCommandLookupCaseAndFallback(ATPortableTestContext& context);
bool ATTestAltirraKeyboardAcceleratorsPortableInvalidContexts(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeCatalogOrderAndSpecialKeys(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeCaseInsensitiveFilter(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeEditorSortOrder(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeBindReplacementAndPreservation(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeRemoveSingleRow(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeATKMapRoundTripAndSchema(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeATKMapDuplicateAndRangeRules(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeATKMapMalformedAtomicAndLimit(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeATKMapUTFEncodingsAndBMPBoundary(ATPortableTestContext& context);
bool ATTestAltirraEnhancedTextNoneClearsWithoutAdvancing(ATPortableTestContext& context);
bool ATTestAltirraEnhancedTextSoftwareScreenAndCursor(ATPortableTestContext& context);
bool ATTestAltirraEnhancedTextSoftwareInverseAndCustomGlyph(ATPortableTestContext& context);
bool ATTestAltirraEnhancedTextDefaultFontClassification(ATPortableTestContext& context);
bool ATTestAltirraEnhancedTextHardwareModeHistoryAndScales(ATPortableTestContext& context);
bool ATTestAltirraEnhancedTextHardwareATASCIIAndInverse(ATPortableTestContext& context);
bool ATTestAltirraEnhancedTextSnapshotSurvivesModeAndScreenChanges(ATPortableTestContext& context);
bool ATTestAltirraSettingsTags(ATPortableTestContext& context);
bool ATTestAltirraSettingsMetadata(ATPortableTestContext& context);
bool ATTestAltirraSettingsEnumeration(ATPortableTestContext& context);
bool ATTestAltirraSettingsFindName(ATPortableTestContext& context);
bool ATTestAltirraSettingsIdGeneration(ATPortableTestContext& context);
bool ATTestAltirraSettingsStockProfiles(ATPortableTestContext& context);
bool ATTestAltirraSettingsDefaultMapping(ATPortableTestContext& context);
bool ATTestAltirraSettingsDeleteDefault(ATPortableTestContext& context);
bool ATTestAltirraSettingsSavedFallback(ATPortableTestContext& context);
bool ATTestAltirraSettingsInheritance(ATPortableTestContext& context);
bool ATTestAltirraSettingsCycleFallback(ATPortableTestContext& context);
bool ATTestAltirraSettingsCategoryOrder(ATPortableTestContext& context);
bool ATTestAltirraSettingsSaveRouting(ATPortableTestContext& context);
bool ATTestAltirraSettingsSavedMaskMerge(ATPortableTestContext& context);
bool ATTestAltirraSettingsFailedSaveMask(ATPortableTestContext& context);
bool ATTestAltirraSettingsSaveSuppression(ATPortableTestContext& context);
bool ATTestAltirraSettingsSwitchSequence(ATPortableTestContext& context);
bool ATTestAltirraSettingsLoadLast(ATPortableTestContext& context);
bool ATTestAltirraSettingsResetFlag(ATPortableTestContext& context);
bool ATTestAltirraSettingsMissingHost(ATPortableTestContext& context);
bool ATTestAltirraSettingsCallbackRemoval(ATPortableTestContext& context);
bool ATTestAltirraSettingsCallbackDuplicates(ATPortableTestContext& context);
bool ATTestAltirraSettingsCallbackGrowth(ATPortableTestContext& context);
bool ATTestAltirraSettingsCallbackProfileNotifications(ATPortableTestContext& context);
bool ATTestAltirraSettingsCallbackOwnerLifetime(ATPortableTestContext& context);
bool ATTestAltirraSettingsCallbackReentry(ATPortableTestContext& context);
bool ATTestAltirraSettingsCallbackException(ATPortableTestContext& context);
bool ATTestAltirraSettingsHostDetach(ATPortableTestContext& context);
bool ATTestAltirraSettingsHostDetachFromCallback(ATPortableTestContext& context);
bool ATTestAltirraSettingsSwitchDetach(ATPortableTestContext& context);
bool ATTestAltirraSettingsNVRAMProfiles(ATPortableTestContext& context);
bool ATTestAltirraSettingsNVRAMLegacy(ATPortableTestContext& context);
bool ATTestAltirraSettingsNVRAMCategoryGate(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveRetention(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveRewindFarHistory(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveViewLifetime(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveShutdownPending(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveEarlierSubscriberShutdown(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveCaptureFailure(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveApplyFailure(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveInvalidSnapshot(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveNMIException(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveCaptureReentry(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveCancelCapture(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveResetDuringCapture(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveCancelApply(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveApplyReentry(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveReleaseDuringCapture(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveReleaseDuringApply(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveRewindQueryCancellation(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveCadenceQueryCancellation(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveQueryOwnerLifetime(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveDefaultClock(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveEventException(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveDefaults(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveConnections(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveNTSC(ATPortableTestContext& context);
bool ATTestAltirraAutoSavePAL(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveWallClock(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveMetadata(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveImagePAR(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveDiskTransfer(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveNMI(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveWrongNMI(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveDisablePending(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveResetPending(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveRestoreCPUAndRAM(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveRewindThreshold(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveBranchAndStaleView(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveDisableClears(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveResetHistory(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveAppendViews(ATPortableTestContext& context);
bool ATTestAltirraAutoSaveSeparateMachines(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogPlain(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogFormatted(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogTags(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogUnsignedTicks(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogTapeTimes(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogElapsedTimes(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogUnavailableContext(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogDisabledAndUnknown(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogLongMessages(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogConsoleReentry(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogSecondaryReentry(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogProviderReentry(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogShutdownDuringConsole(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogRebindDuringConsole(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogRebindDuringProvider(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogShutdownRestart(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogFileOutput(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogLiveBeam(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogDeferredMachineAttachment(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogLiveTape(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogLiveClock(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogRequestedMetadata(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetInterfaces(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetModes(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetLiveRegisters(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetNativeRegisters(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetEnterNative(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetRegisterWidths(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetEnterEmulation(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetMidInstruction(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetSetPC(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetBankedReadWrite(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetReadSideEffects(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetBulkRead(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetAddressSpaces(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetBulkWrap(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetTaggedBulkWrap(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetSeparateMachines(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetRequiredServices(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetDisassembly(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetClock(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetHistoryEnable(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetHistoryGolden(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetHistoryRanges(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetHistoryRing(ATPortableTestContext& context);
bool ATTestAltirraDebugTargetHistoryOtherOwner(ATPortableTestContext& context);
bool ATTestAltirraMemoryManagerFastBanks(ATPortableTestContext& context);
bool ATTestAltirraMemoryManagerFastPartialBank(ATPortableTestContext& context);
bool ATTestAltirraMemoryManagerFastUnmappedBanks(ATPortableTestContext& context);
bool ATTestAltirraMemoryManagerFastReadOnlyBanks(ATPortableTestContext& context);
bool ATTestAltirraOptionsDefaults(ATPortableTestContext& context);
bool ATTestAltirraOptionsLegacyLoad(ATPortableTestContext& context);
bool ATTestAltirraOptionsSaveSchema(ATPortableTestContext& context);
bool ATTestAltirraOptionsEmptyLoad(ATPortableTestContext& context);
bool ATTestAltirraOptionsEnums(ATPortableTestContext& context);
bool ATTestAltirraOptionsDirtyGate(ATPortableTestContext& context);
bool ATTestAltirraOptionsNestedSave(ATPortableTestContext& context);
bool ATTestAltirraOptionsFlashDefaults(ATPortableTestContext& context);
bool ATTestAltirraOptionsResumeWithoutHold(ATPortableTestContext& context);
bool ATTestAltirraOptionsCallbacks(ATPortableTestContext& context);
bool ATTestAltirraOptionsCallbackRemoval(ATPortableTestContext& context);
bool ATTestAltirraOptionsCallbackReallocation(ATPortableTestContext& context);
bool ATTestAltirraOptionsCallbackReplacement(ATPortableTestContext& context);
bool ATTestAltirraOptionsCallbackOwnerLifetime(ATPortableTestContext& context);
bool ATTestAltirraOptionsCallbackReentry(ATPortableTestContext& context);
bool ATTestAltirraOptionsCallbackImmediateRegistration(ATPortableTestContext& context);
bool ATTestAltirraOptionsDuplicateCallbacks(ATPortableTestContext& context);
bool ATTestAltirraKMKJZInterfaces(ATPortableTestContext& context);
bool ATTestAltirraKMKJZFactorySettings(ATPortableTestContext& context);
bool ATTestAltirraKMKJZSettings(ATPortableTestContext& context);
bool ATTestAltirraKMKJZPBISelection(ATPortableTestContext& context);
bool ATTestAltirraKMKJZPBIIDChange(ATPortableTestContext& context);
bool ATTestAltirraKMKJZUnselectedControl(ATPortableTestContext& context);
bool ATTestAltirraKMKJZEmptyBus(ATPortableTestContext& context);
bool ATTestAltirraKMKJZChildren(ATPortableTestContext& context);
bool ATTestAltirraKMKJZOwnership(ATPortableTestContext& context);
bool ATTestAltirraKMKJZWordPIO(ATPortableTestContext& context);
bool ATTestAltirraKMKJZBytePIO(ATPortableTestContext& context);
bool ATTestAltirraKMKJZHighLatch(ATPortableTestContext& context);
bool ATTestAltirraKMKJZMultiSector(ATPortableTestContext& context);
bool ATTestAltirraKMKJZMasterSlave(ATPortableTestContext& context);
bool ATTestAltirraKMKJZSlaveOnly(ATPortableTestContext& context);
bool ATTestAltirraKMKJZReadOnly(ATPortableTestContext& context);
bool ATTestAltirraKMKJZResetPIO(ATPortableTestContext& context);
bool ATTestAltirraKMKJZColdResetPIO(ATPortableTestContext& context);
bool ATTestAltirraKMKJZRTC(ATPortableTestContext& context);
bool ATTestAltirraKMKJZNVRAMGuard(ATPortableTestContext& context);
bool ATTestAltirraKMKJZNVRAMProfile(ATPortableTestContext& context);
bool ATTestAltirraKMKJZNVRAMInitial(ATPortableTestContext& context);
bool ATTestAltirraKMKJZNVRAMManager(ATPortableTestContext& context);
bool ATTestAltirraKMKJZDiagnostics(ATPortableTestContext& context);
bool ATTestAltirraKMKJZInitIdempotent(ATPortableTestContext& context);
bool ATTestAltirraKMKJZUninitialized(ATPortableTestContext& context);
bool ATTestAltirraKMKJZMissingServices(ATPortableTestContext& context);
bool ATTestAltirraKMKJZRestart(ATPortableTestContext& context);
bool ATTestAltirraKMKJZShutdownDisk(ATPortableTestContext& context);
bool ATTestAltirraKMKJZServicesIdempotent(ATPortableTestContext& context);
bool ATTestAltirraKMKJZButtons(ATPortableTestContext& context);
bool ATTestAltirraKMKJZV1Banks(ATPortableTestContext& context);
bool ATTestAltirraKMKJZMainBanks(ATPortableTestContext& context);
bool ATTestAltirraKMKJZRAMBanks(ATPortableTestContext& context);
bool ATTestAltirraKMKJZSDXBanks(ATPortableTestContext& context);
bool ATTestAltirraKMKJZCartPassThrough(ATPortableTestContext& context);
bool ATTestAltirraKMKJZCartGating(ATPortableTestContext& context);
bool ATTestAltirraKMKJZMainFlashID(ATPortableTestContext& context);
bool ATTestAltirraKMKJZFlashPBIIsolation(ATPortableTestContext& context);
bool ATTestAltirraKMKJZSDXFlashID(ATPortableTestContext& context);
bool ATTestAltirraKMKJZFlashProgram(ATPortableTestContext& context);
bool ATTestAltirraKMKJZFlashErase(ATPortableTestContext& context);
bool ATTestAltirraKMKJZFlashReset(ATPortableTestContext& context);
bool ATTestAltirraKMKJZFirmware(ATPortableTestContext& context);
bool ATTestAltirraKMKJZFirmwareReload(ATPortableTestContext& context);
bool ATTestAltirraKMKJZFirmwareSave(ATPortableTestContext& context);
bool ATTestAltirraKMKJZNoIndicators(ATPortableTestContext& context);
bool ATTestAltirraKMKJZWriteProtectGPIO(ATPortableTestContext& context);
bool ATTestAltirraKMKJZCPU(ATPortableTestContext& context);
bool ATTestAltirraKMKJZIRQEnableById(ATPortableTestContext& context);
bool ATTestAltirraKMKJZIRQRegisterByRevision(ATPortableTestContext& context);
bool ATTestAltirraKMKJZIRQEnableDisable(ATPortableTestContext& context);
bool ATTestAltirraKMKJZIRQWarmReset(ATPortableTestContext& context);
bool ATTestAltirraKMKJZIRQStatusAllIds(ATPortableTestContext& context);
bool ATTestAltirraKMKJZIRQOtherOwnerSurvives(ATPortableTestContext& context);
bool ATTestAltirraKMKJZRevisionButtons(ATPortableTestContext& context);
bool ATTestAltirraKMKJZCovoxRevisionAndLifecycle(ATPortableTestContext& context);
bool ATTestAltirraKMKJZCovoxMonoOutput(ATPortableTestContext& context);
bool ATTestAltirraKMKJZCovoxRevisionSwitchNoDuplicate(ATPortableTestContext& context);
bool ATTestAltirraKMKJZLiveCoreServices(ATPortableTestContext& context);
bool ATTestAltirraKMKJZCartridgeRebind(ATPortableTestContext& context);
bool ATTestAltirraKMKJZDirectDestruction(ATPortableTestContext& context);
bool ATTestAltirraKMKJZIRQMaskAndSticky(ATPortableTestContext& context);
bool ATTestAltirraKMKJZNoIRQOnLegacy(ATPortableTestContext& context);
bool ATTestAltirraKMKJZCovoxAudioRebind(ATPortableTestContext& context);
bool ATTestAltirraKMKJZCovoxResetAndGating(ATPortableTestContext& context);
bool ATTestAltirraSIDEInterfaces(ATPortableTestContext& context);
bool ATTestAltirraSIDE3FactorySettings(ATPortableTestContext& context);
bool ATTestAltirraSIDE3RegisterBanks(ATPortableTestContext& context);
bool ATTestAltirraSIDE3RAMBanking(ATPortableTestContext& context);
bool ATTestAltirraSIDE3RAMAperture(ATPortableTestContext& context);
bool ATTestAltirraSIDE3MemoryDMA(ATPortableTestContext& context);
bool ATTestAltirraSIDE3SDRead(ATPortableTestContext& context);
bool ATTestAltirraSIDE3SDWrite(ATPortableTestContext& context);
bool ATTestAltirraSIDE3RTC(ATPortableTestContext& context);
bool ATTestAltirraSIDE3Snapshot(ATPortableTestContext& context);
bool ATTestAltirraSIDE3CPU(ATPortableTestContext& context);
bool ATTestAltirraSIDE3EightMegabyteRAM(ATPortableTestContext& context);
bool ATTestAltirraSIDE3FlashBanking(ATPortableTestContext& context);
bool ATTestAltirraSIDE3SDMultiple(ATPortableTestContext& context);
bool ATTestAltirraSIDE3SDReadOnly(ATPortableTestContext& context);
bool ATTestAltirraSIDE3SDReadDMA(ATPortableTestContext& context);
bool ATTestAltirraSIDE3SnapshotDMA(ATPortableTestContext& context);
bool ATTestAltirraSIDE3RTCProfile(ATPortableTestContext& context);
bool ATTestAltirraSIDE3FullMachine(ATPortableTestContext& context);
bool ATTestAltirraMidiOutputVoiceMessages(ATPortableTestContext& context);
bool ATTestAltirraMidiOutputRunningStatusRealtime(ATPortableTestContext& context);
bool ATTestAltirraMidiOutputSystemCommon(ATPortableTestContext& context);
bool ATTestAltirraMidiOutputSysEx(ATPortableTestContext& context);
bool ATTestAltirraMidiOutputBaudAndReset(ATPortableTestContext& context);
bool ATTestAltirraMidiMateFactoryAndBus(ATPortableTestContext& context);
bool ATTestAltirraMidiMateMotorGateAndBaud(ATPortableTestContext& context);
bool ATTestAltirraMidiMateDetachAndRemoval(ATPortableTestContext& context);
bool ATTestAltirraMidiMateReceiveThroughPokey(ATPortableTestContext& context);
bool ATTestAltirraMidiMateRemovalWithPendingRead(ATPortableTestContext& context);
bool ATTestAltirraMidiMateTransmitThroughPokey(ATPortableTestContext& context);
bool ATTestAltirraSIDERTCCallbackManager(ATPortableTestContext& context);
bool ATTestAltirraSIDEIdentity(ATPortableTestContext& context);
bool ATTestAltirraSIDEEmptyBus(ATPortableTestContext& context);
bool ATTestAltirraSIDEChildren(ATPortableTestContext& context);
bool ATTestAltirraSIDEOwnership(ATPortableTestContext& context);
bool ATTestAltirraSIDEReadWrite(ATPortableTestContext& context);
bool ATTestAltirraSIDEMultiSector(ATPortableTestContext& context);
bool ATTestAltirraSIDEReadOnly(ATPortableTestContext& context);
bool ATTestAltirraSIDEWordPIO(ATPortableTestContext& context);
bool ATTestAltirraSIDEDebugPeek(ATPortableTestContext& context);
bool ATTestAltirraSIDEResetAliases(ATPortableTestContext& context);
bool ATTestAltirraSIDEIDEDisable(ATPortableTestContext& context);
bool ATTestAltirraSIDEHotRemoval(ATPortableTestContext& context);
bool ATTestAltirraSIDEColdReset(ATPortableTestContext& context);
bool ATTestAltirraSIDECPU(ATPortableTestContext& context);
bool ATTestAltirraSIDEInitIdempotent(ATPortableTestContext& context);
bool ATTestAltirraSIDEUninitialized(ATPortableTestContext& context);
bool ATTestAltirraSIDEMissingServices(ATPortableTestContext& context);
bool ATTestAltirraSIDERestart(ATPortableTestContext& context);
bool ATTestAltirraSIDECartridgeRebind(ATPortableTestContext& context);
bool ATTestAltirraSIDEInitialCCTLGate(ATPortableTestContext& context);
bool ATTestAltirraSIDEDirectDestruction(ATPortableTestContext& context);
bool ATTestAltirraSIDESDXBanks(ATPortableTestContext& context);
bool ATTestAltirraSIDETopBanks(ATPortableTestContext& context);
bool ATTestAltirraSIDE16KBanks(ATPortableTestContext& context);
bool ATTestAltirraSIDEBankPriority(ATPortableTestContext& context);
bool ATTestAltirraSIDESwitchSense(ATPortableTestContext& context);
bool ATTestAltirraSIDEButtons(ATPortableTestContext& context);
bool ATTestAltirraSIDECartridgeGates(ATPortableTestContext& context);
bool ATTestAltirraSIDEFlashID(ATPortableTestContext& context);
bool ATTestAltirraSIDEFlashProgram(ATPortableTestContext& context);
bool ATTestAltirraSIDEFlashEraseDebug(ATPortableTestContext& context);
bool ATTestAltirraSIDEFlashReset(ATPortableTestContext& context);
bool ATTestAltirraSIDEFirmware(ATPortableTestContext& context);
bool ATTestAltirraSIDEFirmwareSave(ATPortableTestContext& context);
bool ATTestAltirraSIDENoIndicators(ATPortableTestContext& context);
bool ATTestAltirraSIDERegisterDecode(ATPortableTestContext& context);
bool ATTestAltirraSIDERTCSerial(ATPortableTestContext& context);
bool ATTestAltirraSIDERTCRange(ATPortableTestContext& context);
bool ATTestAltirraSIDERTCAbort(ATPortableTestContext& context);
bool ATTestAltirraSIDERTCProfile(ATPortableTestContext& context);
bool ATTestAltirraSIDERTCInitialNVRAM(ATPortableTestContext& context);
bool ATTestAltirraSIDERTCReset(ATPortableTestContext& context);
bool ATTestAltirraSIDERTCRestart(ATPortableTestContext& context);
bool ATTestAltirraSIDEDiagnostics(ATPortableTestContext& context);
bool ATTestAltirraSIDEStateBanks(ATPortableTestContext& context);
bool ATTestAltirraSIDEStateRead(ATPortableTestContext& context);
bool ATTestAltirraSIDEStateWrite(ATPortableTestContext& context);
bool ATTestAltirraSIDEStateControl(ATPortableTestContext& context);
bool ATTestAltirraSIDEStateRemoved(ATPortableTestContext& context);
bool ATTestAltirraSIDEStateDefault(ATPortableTestContext& context);
bool ATTestAltirraSIDEStatePersistentStorage(ATPortableTestContext& context);
bool ATTestAltirraSIDEStatePhysicalSwitch(ATPortableTestContext& context);
bool ATTestAltirraSIDEStateCartGates(ATPortableTestContext& context);
bool ATTestAltirraMyIDEInterfaces(ATPortableTestContext& context);
bool ATTestAltirraMyIDEFactorySettings(ATPortableTestContext& context);
bool ATTestAltirraMyIDEMappings(ATPortableTestContext& context);
bool ATTestAltirraMyIDEChildren(ATPortableTestContext& context);
bool ATTestAltirraMyIDEOwnership(ATPortableTestContext& context);
bool ATTestAltirraMyIDEReadWrite(ATPortableTestContext& context);
bool ATTestAltirraMyIDEMultiSector(ATPortableTestContext& context);
bool ATTestAltirraMyIDEMasterSlave(ATPortableTestContext& context);
bool ATTestAltirraMyIDESlaveOnly(ATPortableTestContext& context);
bool ATTestAltirraMyIDEReadOnly(ATPortableTestContext& context);
bool ATTestAltirraMyIDEWordPIO(ATPortableTestContext& context);
bool ATTestAltirraMyIDEDebugPeek(ATPortableTestContext& context);
bool ATTestAltirraMyIDELegacyDecode(ATPortableTestContext& context);
bool ATTestAltirraMyIDECPLDDataWindow(ATPortableTestContext& context);
bool ATTestAltirraMyIDECFPowerSequence(ATPortableTestContext& context);
bool ATTestAltirraMyIDEEmptyPowerLatches(ATPortableTestContext& context);
bool ATTestAltirraMyIDEHotRemoval(ATPortableTestContext& context);
bool ATTestAltirraMyIDEColdReset(ATPortableTestContext& context);
bool ATTestAltirraMyIDEInitIdempotent(ATPortableTestContext& context);
bool ATTestAltirraMyIDEUninitialized(ATPortableTestContext& context);
bool ATTestAltirraMyIDEMissingServices(ATPortableTestContext& context);
bool ATTestAltirraMyIDERestart(ATPortableTestContext& context);
bool ATTestAltirraMyIDECartridgeRebind(ATPortableTestContext& context);
bool ATTestAltirraMyIDEDirectDestruction(ATPortableTestContext& context);
bool ATTestAltirraMyIDEROMBanks(ATPortableTestContext& context);
bool ATTestAltirraMyIDERAMBanks(ATPortableTestContext& context);
bool ATTestAltirraMyIDERAMReadOnly(ATPortableTestContext& context);
bool ATTestAltirraMyIDEWindowDisable(ATPortableTestContext& context);
bool ATTestAltirraMyIDEKeyholeRAM(ATPortableTestContext& context);
bool ATTestAltirraMyIDEKeyholeModes(ATPortableTestContext& context);
bool ATTestAltirraMyIDECartridgeGates(ATPortableTestContext& context);
bool ATTestAltirraMyIDEFlashID(ATPortableTestContext& context);
bool ATTestAltirraMyIDEFlashProgram(ATPortableTestContext& context);
bool ATTestAltirraMyIDEFlashDebugPoll(ATPortableTestContext& context);
bool ATTestAltirraMyIDEFlashReset(ATPortableTestContext& context);
bool ATTestAltirraMyIDEFirmware(ATPortableTestContext& context);
bool ATTestAltirraMyIDEFirmwareSave(ATPortableTestContext& context);
bool ATTestAltirraMyIDENoIndicators(ATPortableTestContext& context);
bool ATTestAltirraMyIDEStateRAM(ATPortableTestContext& context);
bool ATTestAltirraMyIDEStateRead(ATPortableTestContext& context);
bool ATTestAltirraMyIDEStateWrite(ATPortableTestContext& context);
bool ATTestAltirraMyIDEStateSlave(ATPortableTestContext& context);
bool ATTestAltirraMyIDEStateCFLatches(ATPortableTestContext& context);
bool ATTestAltirraMyIDEStateAltRegisters(ATPortableTestContext& context);
bool ATTestAltirraMyIDEStateDefault(ATPortableTestContext& context);
bool ATTestAltirraMyIDEStateFlashPersistence(ATPortableTestContext& context);
bool ATTestAltirraMyIDECPU(ATPortableTestContext& context);
bool ATTestAltirraMyIDEStateInvalidPage(ATPortableTestContext& context);
bool ATTestAltirraMyIDEStateCartGates(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardInterfaces(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardClockRebind(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardClockRequired(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioRAMWrap(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQPartialSample(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardFactorySettings(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIdentity(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardMappings(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardDisabledMapping(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardU1MBMapping(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardV2U1MB(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardSRAM(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardWarmColdReset(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardRegistersV2(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardChannelCount(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardVersionRAM(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardMultiplier(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAccumulatorWrap(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardSignedDivision(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardUnsignedDivision(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardLegacyMultiplierAbsent(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardInitIdempotent(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardUninitialized(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardMissingServices(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioRebind(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardMemoryRebind(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardServicesIdempotent(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardReinitialize(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardDirectDestruction(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioBoundary(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioPan(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioWaveform(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioRenderedSteps(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioSegmented(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioSigned(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioMutedPhase(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioRepeat(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioOffset(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioOneShot(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioOneSample(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioChannelRates(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioLiveCount(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioSum(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardAudioWrap(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQBoundary(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQAcknowledge(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQSticky(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQChannelRates(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQDoubleLength(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQOffset(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQRetime(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQInactive(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQReset(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQCoreChange(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQOwnership(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQLongDeadline(ATPortableTestContext& context);
bool ATTestAltirraSoundBoardIRQCPU(ATPortableTestContext& context);
bool ATTestAltirraRS232Interfaces(ATPortableTestContext& context);
bool ATTestAltirraRS232FactorySettings(ATPortableTestContext& context);
bool ATTestAltirraRS232Firmware(ATPortableTestContext& context);
bool ATTestAltirraRS232CIORegistration(ATPortableTestContext& context);
bool ATTestAltirraRS232ChannelIsolation(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOBackpressure(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOLFBackpressure(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOInputTranslation(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOOutputTranslation(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOParity(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOInputParity(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOBaudRates(ATPortableTestContext& context);
bool ATTestAltirraRS232ExtendedBaud(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOUnthrottled(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOInputBuffer(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOStatus(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOFraming(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOControl(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOMonitoredLines(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOAuxRestore(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOBreak(ATPortableTestContext& context);
bool ATTestAltirraRS232CIOReset(ATPortableTestContext& context);
bool ATTestAltirraRS232InitIdempotent(ATPortableTestContext& context);
bool ATTestAltirraRS232Reinitialize(ATPortableTestContext& context);
bool ATTestAltirraRS232Detach(ATPortableTestContext& context);
bool ATTestAltirraRS232Uninitialized(ATPortableTestContext& context);
bool ATTestAltirraRS232MissingServices(ATPortableTestContext& context);
bool ATTestAltirraRS232ServiceRebind(ATPortableTestContext& context);
bool ATTestAltirraRS232DirectDestruction(ATPortableTestContext& context);
bool ATTestAltirraRS232EmulationLevels(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOPoll(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOPollInterrupted(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOFirmwareDownload(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOStub(ATPortableTestContext& context);
bool ATTestAltirraRS232SIODiskBoot(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOHandlerBus(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOStatusAndControl(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOStreamMetadata(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOStreamTransmit(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOStreamReceive(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOStreamCancel(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOZeroClock(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOFormatLimits(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOBlockWrite(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOBlockChecksum(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOBlockAccelerated(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOBlockCompletion(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOBlockReset(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOBlockLimits(ATPortableTestContext& context);
bool ATTestAltirraRS232SIOFramingStatus(ATPortableTestContext& context);
bool ATTestAltirraRS232Printer(ATPortableTestContext& context);
bool ATTestAltirraRS232PrinterStatus(ATPortableTestContext& context);
bool ATTestAltirraRS232PrinterChecksum(ATPortableTestContext& context);
bool ATTestAltirraRS232PrinterFallback(ATPortableTestContext& context);
bool ATTestAltirraRS232PrinterAfterModeChange(ATPortableTestContext& context);
bool ATTestAltirraRS232PrinterTruncated(ATPortableTestContext& context);
bool ATTestAltirraRS232PrinterMissingService(ATPortableTestContext& context);
bool ATTestAltirraRS232NetworkCIOReceive(ATPortableTestContext& context);
bool ATTestAltirraRS232NetworkCIOTransmit(ATPortableTestContext& context);
bool ATTestAltirraRS232NetworkSIOReceive(ATPortableTestContext& context);
bool ATTestAltirraRS232NetworkSIOTransmit(ATPortableTestContext& context);
bool ATTestAltirraRS232NetworkDTR(ATPortableTestContext& context);
bool ATTestAltirraRS232NetworkReset(ATPortableTestContext& context);
bool ATTestAltirraRS232NetworkQueuedShutdown(ATPortableTestContext& context);
bool ATTestAltirraRS232NetworkOutgoing(ATPortableTestContext& context);
bool ATTestAltirraRS232NetworkModeSwitch(ATPortableTestContext& context);
bool ATTestAltirraSX212Interfaces(ATPortableTestContext& context);
bool ATTestAltirraSX212FactorySettings(ATPortableTestContext& context);
bool ATTestAltirraSX212EmulationLevels(ATPortableTestContext& context);
bool ATTestAltirraSX212CIORegistration(ATPortableTestContext& context);
bool ATTestAltirraSX212CIOOpenPermissions(ATPortableTestContext& context);
bool ATTestAltirraSX212CIOConcurrent(ATPortableTestContext& context);
bool ATTestAltirraSX212CIOBackpressure(ATPortableTestContext& context);
bool ATTestAltirraSX212CIOBreak(ATPortableTestContext& context);
bool ATTestAltirraSX212CIOReset(ATPortableTestContext& context);
bool ATTestAltirraSX212CIOLFReopen(ATPortableTestContext& context);
bool ATTestAltirraSX212Reinitialize(ATPortableTestContext& context);
bool ATTestAltirraSX212InitIdempotent(ATPortableTestContext& context);
bool ATTestAltirraSX212Uninitialized(ATPortableTestContext& context);
bool ATTestAltirraSX212MissingServices(ATPortableTestContext& context);
bool ATTestAltirraSX212DirectDestruction(ATPortableTestContext& context);
bool ATTestAltirraSX212CIORebind(ATPortableTestContext& context);
bool ATTestAltirraSX212SIOEcho(ATPortableTestContext& context);
bool ATTestAltirraSX212SIORateBounds(ATPortableTestContext& context);
bool ATTestAltirraSX212SIOMotor(ATPortableTestContext& context);
bool ATTestAltirraSX212SIOInitialMotor(ATPortableTestContext& context);
bool ATTestAltirraSX212SIOSpeedLine(ATPortableTestContext& context);
bool ATTestAltirraSX212SIOCommandLine(ATPortableTestContext& context);
bool ATTestAltirraSX212SIOModeIsolation(ATPortableTestContext& context);
bool ATTestAltirraSX212SIORebind(ATPortableTestContext& context);
bool ATTestAltirraMPP1000EInterfaces(ATPortableTestContext& context);
bool ATTestAltirraMPP1000EFactorySettings(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ESettings(ATPortableTestContext& context);
bool ATTestAltirraMPP1000EIdlePins(ATPortableTestContext& context);
bool ATTestAltirraMPP1000EUninitialized(ATPortableTestContext& context);
bool ATTestAltirraMPP1000EMissingServices(ATPortableTestContext& context);
bool ATTestAltirraMPP1000EPortRelease(ATPortableTestContext& context);
bool ATTestAltirraMPP1000EDirectDestruction(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkReceive(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkTransmit(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkBadStop(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkFalseStart(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkStartBoundary(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkClockRate(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkInitialHook(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkColdResetHook(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkReinitialize(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkInitIdempotent(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkResetTransmit(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkResetReceive(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkRing(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkHangup(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkQueuedShutdown(ATPortableTestContext& context);
bool ATTestAltirraMPP1000ENetworkPulseDial(ATPortableTestContext& context);
bool ATTestAltirraPocketModemInterfaces(ATPortableTestContext& context);
bool ATTestAltirraPocketModemFactorySettings(ATPortableTestContext& context);
bool ATTestAltirraPocketModemSettings(ATPortableTestContext& context);
bool ATTestAltirraPocketModemInitialLines(ATPortableTestContext& context);
bool ATTestAltirraPocketModemUninitialized(ATPortableTestContext& context);
bool ATTestAltirraPocketModemMissingServices(ATPortableTestContext& context);
bool ATTestAltirraPocketModemReinitialize(ATPortableTestContext& context);
bool ATTestAltirraPocketModemDirectDestruction(ATPortableTestContext& context);
bool ATTestAltirraPocketModemSchedulerOwnership(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkReceive(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkTransmit(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkBaudRates(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkRateBounds(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkModes(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkModeTiming(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkPartialMode(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkReceiveGate(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkColdReset(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkRing(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkPulseDial(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkInitIdempotent(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkInitialAnswerMode(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkSIOIdempotent(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkPulseDeadline(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkHangupCancelsDial(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkRingSchedulerOwnership(ATPortableTestContext& context);
bool ATTestAltirraPocketModemNetworkQueuedShutdown(ATPortableTestContext& context);
bool ATTestAltirraModem1030Interfaces(ATPortableTestContext& context);
bool ATTestAltirraModem1030FactorySettings(ATPortableTestContext& context);
bool ATTestAltirraModem1030Firmware(ATPortableTestContext& context);
bool ATTestAltirraModem1030FirmwareTruncated(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIORegistration(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOOpenState(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOBufferCounters(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOLoopback(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOInputTranslation(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOBinary(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOInputParity(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOOutputParity(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOBackpressure(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOLFBackpressure(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOOverflow(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOIllegalCommand(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOReopen(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOBreak(ATPortableTestContext& context);
bool ATTestAltirraModem1030Reinitialize(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIOResume(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIORate(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIOLoopback(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIOCarrierIRQ(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIOToneModes(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIOColdReset(ATPortableTestContext& context);
bool ATTestAltirraModem1030EmulationLevels(ATPortableTestContext& context);
bool ATTestAltirraModem1030NetworkIncoming(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOStatusFlags(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOHeavyOutput(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOReset(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOClose(ATPortableTestContext& context);
bool ATTestAltirraModem1030InitIdempotent(ATPortableTestContext& context);
bool ATTestAltirraModem1030MissingServices(ATPortableTestContext& context);
bool ATTestAltirraModem1030DirectDestruction(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIOHandlerFull(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIOHandlerStub(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIOModemLink(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIOBootStatus(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIOBootReset(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIOFirmwareMissing(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIOBootstrapSuspended(ATPortableTestContext& context);
bool ATTestAltirraModem1030SIOROMStream(ATPortableTestContext& context);
bool ATTestAltirraModem1030NetworkTransmit(ATPortableTestContext& context);
bool ATTestAltirraModem1030NetworkCIOReceive(ATPortableTestContext& context);
bool ATTestAltirraModem1030NetworkCIOTransmit(ATPortableTestContext& context);
bool ATTestAltirraModem1030NetworkPulseDial(ATPortableTestContext& context);
bool ATTestAltirraModem1030NetworkToneDial(ATPortableTestContext& context);
bool ATTestAltirraModem1030NetworkAutoAnswer(ATPortableTestContext& context);
bool ATTestAltirraModem1030NetworkShutdown(ATPortableTestContext& context);
bool ATTestAltirraModem1030CIOCarrierTimeout(ATPortableTestContext& context);
bool ATTestAltirraModem1030ServiceRebind(ATPortableTestContext& context);
bool ATTestAltirraModem1030NetworkCloseCancelsWait(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullNetworkReceive(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullNetworkTransmit(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullNetworkBadStop(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullNetworkShortStart(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullNetworkHangup(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullNetworkQueuedShutdown(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullNetworkPulseDial(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullNetworkColdReset(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullInterfaces(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullFirmwareMap(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullFirmwareStable(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullFirmwareMissing(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullFirmwareTruncated(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullExternalFirmware(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullCPU(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullProgramBanks(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullExternalROMBanks(ATPortableTestContext& context);
bool ATTestAltirraModem1030Full835ExternalBus(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullLoopback(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullReadyPin(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullAudioGate(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullSettings(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullHostReset(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullHistory(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullStep(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullShutdown(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullRestart(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullSIOIdle(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullSIOReceive(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullSIOTruncate(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullSIOReset(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullSIOTransmit(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullSIOFraming(ATPortableTestContext& context);
bool ATTestAltirraModem1030Full835DataPin(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullCommandPin(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullCommandInitial(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullCommandIRQ(ATPortableTestContext& context);
bool ATTestAltirraModem1030FullSIOControl(ATPortableTestContext& context);
bool ATTestAltirra1450Interfaces(ATPortableTestContext& context);
bool ATTestAltirra1450PBI(ATPortableTestContext& context);
bool ATTestAltirra1450Firmware(ATPortableTestContext& context);
bool ATTestAltirra1450HandlerMissing(ATPortableTestContext& context);
bool ATTestAltirra1450HandlerUnavailable(ATPortableTestContext& context);
bool ATTestAltirra1450HandlerTruncated(ATPortableTestContext& context);
bool ATTestAltirra1450HandlerSignature(ATPortableTestContext& context);
bool ATTestAltirra1450ControllerMissing(ATPortableTestContext& context);
bool ATTestAltirra1450ControllerInvalid(ATPortableTestContext& context);
bool ATTestAltirra1450ControllerTruncated(ATPortableTestContext& context);
bool ATTestAltirra1450Post(ATPortableTestContext& context);
bool ATTestAltirra1450Status(ATPortableTestContext& context);
bool ATTestAltirra1450ReadSector(ATPortableTestContext& context);
bool ATTestAltirra1450ReadAbsent(ATPortableTestContext& context);
bool ATTestAltirra1450ReadOutOfRange(ATPortableTestContext& context);
bool ATTestAltirra1450ReadZero(ATPortableTestContext& context);
bool ATTestAltirra1450WriteSector(ATPortableTestContext& context);
bool ATTestAltirra1450WriteProtected(ATPortableTestContext& context);
bool ATTestAltirra1450DataChecksum(ATPortableTestContext& context);
bool ATTestAltirra1450CommandChecksum(ATPortableTestContext& context);
bool ATTestAltirra1450UnsupportedCommand(ATPortableTestContext& context);
bool ATTestAltirra1450UnitSelection(ATPortableTestContext& context);
bool ATTestAltirra1450Attention(ATPortableTestContext& context);
bool ATTestAltirra1450ReceiveTimeout(ATPortableTestContext& context);
bool ATTestAltirra1450TransmitTiming(ATPortableTestContext& context);
bool ATTestAltirra1450ReceiveTiming(ATPortableTestContext& context);
bool ATTestAltirra1450MotorTimeout(ATPortableTestContext& context);
bool ATTestAltirra1450Format(ATPortableTestContext& context);
bool ATTestAltirra1450ResetTransfer(ATPortableTestContext& context);
bool ATTestAltirra1450Shutdown(ATPortableTestContext& context);
bool ATTestAltirra1400XLInterfaces(ATPortableTestContext& context);
bool ATTestAltirra1400XLSettings(ATPortableTestContext& context);
bool ATTestAltirra1400XLFirmwareBanks(ATPortableTestContext& context);
bool ATTestAltirra1400XLFirmwareReadOnly(ATPortableTestContext& context);
bool ATTestAltirra1400XLFirmwareMissing(ATPortableTestContext& context);
bool ATTestAltirra1400XLFirmwareReload(ATPortableTestContext& context);
bool ATTestAltirra1400XLFirmwareInvalid(ATPortableTestContext& context);
bool ATTestAltirra1400XLFirmwareUnavailable(ATPortableTestContext& context);
bool ATTestAltirra1400XLFirmwareTruncated(ATPortableTestContext& context);
bool ATTestAltirra1400XLSelection(ATPortableTestContext& context);
bool ATTestAltirra1400XLPreselected(ATPortableTestContext& context);
bool ATTestAltirra1400XLVotraxDelays(ATPortableTestContext& context);
bool ATTestAltirra1400XLVotraxLatch(ATPortableTestContext& context);
bool ATTestAltirra1400XLVotraxRestrobe(ATPortableTestContext& context);
bool ATTestAltirra1400XLVotraxEnablePending(ATPortableTestContext& context);
bool ATTestAltirra1400XLVotraxDisable(ATPortableTestContext& context);
bool ATTestAltirra1400XLVotraxStatus(ATPortableTestContext& context);
bool ATTestAltirra1400XLVotraxWriteMirrors(ATPortableTestContext& context);
bool ATTestAltirra1400XLRegisterDecode(ATPortableTestContext& context);
bool ATTestAltirra1400XLAddressBounds(ATPortableTestContext& context);
bool ATTestAltirra1400XLDiskAttention(ATPortableTestContext& context);
bool ATTestAltirra1400XLAudioGates(ATPortableTestContext& context);
bool ATTestAltirra1400XLDialTone(ATPortableTestContext& context);
bool ATTestAltirra1400XLACIARegisters(ATPortableTestContext& context);
bool ATTestAltirra1400XLACIATransmitIRQ(ATPortableTestContext& context);
bool ATTestAltirra1400XLCombinedIRQ(ATPortableTestContext& context);
bool ATTestAltirra1400XLWarmReset(ATPortableTestContext& context);
bool ATTestAltirra1400XLResetPhoneme(ATPortableTestContext& context);
bool ATTestAltirra1400XLShutdownPending(ATPortableTestContext& context);
bool ATTestAltirra1400XLShutdownAsserted(ATPortableTestContext& context);
bool ATTestAltirra1400XLCPU(ATPortableTestContext& context);
bool ATTestAltirraModemTCPOutboundTransfer(ATPortableTestContext& context);
bool ATTestAltirraModem1030Audio(ATPortableTestContext& context);
bool ATTestAltirraModem1030AudioRebind(ATPortableTestContext& context);
bool ATTestAltirraModemInitIdempotent(ATPortableTestContext& context);
bool ATTestAltirraModemFactoryServices(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkBinaryTransfer(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkBaudBanners(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkNumericBanner(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkIPCommand(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkOutboundDisabled(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkRefusal(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkEscapeAndResume(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkInterruptedEscape(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkDTRHangup(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkIncomingAnswer(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkInitialRingDuration(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkAutoAnswerDTR(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkIncomingIPv6(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkDrainOnClose(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkQueuedShutdown(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkReadReadyOwner(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkReadReadyShutdown(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkListenBeforeInit(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkListenerRebind(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkResumeQueuedRead(ATPortableTestContext& context);
bool ATTestAltirraModemNetwork1030EarlyRead(ATPortableTestContext& context);
bool ATTestAltirraModemNetwork1030Pulse(ATPortableTestContext& context);
bool ATTestAltirraModemNetwork1030AnswerCancelsDial(ATPortableTestContext& context);
bool ATTestAltirraModemNetwork1030Tone(ATPortableTestContext& context);
bool ATTestAltirraModemNetworkFullHandshake(ATPortableTestContext& context);
bool ATTestDevicesModemSoundDeferredToneChange(ATPortableTestContext& context);
bool ATTestAltirraModemRegisters(ATPortableTestContext& context);
bool ATTestAltirraModemInterfaces(ATPortableTestContext& context);
bool ATTestAltirraModemSettings(ATPortableTestContext& context);
bool ATTestAltirraModemSettingsClamp(ATPortableTestContext& context);
bool ATTestAltirraModemAttention(ATPortableTestContext& context);
bool ATTestAltirraModemCommandDeadline(ATPortableTestContext& context);
bool ATTestAltirraModemEchoAndEditing(ATPortableTestContext& context);
bool ATTestAltirraModemQuietAndNumeric(ATPortableTestContext& context);
bool ATTestAltirraModemErrors(ATPortableTestContext& context);
bool ATTestAltirraModemRegisterQueries(ATPortableTestContext& context);
bool ATTestAltirraModemRegisterWrites(ATPortableTestContext& context);
bool ATTestAltirraModemRegisterFormatting(ATPortableTestContext& context);
bool ATTestAltirraModemInvalidRegisterValues(ATPortableTestContext& context);
bool ATTestAltirraModemNumericOverflow(ATPortableTestContext& context);
bool ATTestAltirraModemCommandCapacity(ATPortableTestContext& context);
bool ATTestAltirraModemRepeatCommand(ATPortableTestContext& context);
bool ATTestAltirraModemSavedProfile(ATPortableTestContext& context);
bool ATTestAltirraModemProfileReport(ATPortableTestContext& context);
bool ATTestAltirraModemColdReset(ATPortableTestContext& context);
bool ATTestAltirraModemWarmReset(ATPortableTestContext& context);
bool ATTestAltirraModemCommandTimeout(ATPortableTestContext& context);
bool ATTestAltirraModemCarrierControl(ATPortableTestContext& context);
bool ATTestAltirraModemRTSFlowControl(ATPortableTestContext& context);
bool ATTestAltirraModemFlush(ATPortableTestContext& context);
bool ATTestAltirraModemReadReady(ATPortableTestContext& context);
bool ATTestAltirraModemFraming(ATPortableTestContext& context);
bool ATTestAltirraModemSX212(ATPortableTestContext& context);
bool ATTestAltirraModem1030(ATPortableTestContext& context);
bool ATTestAltirraModemLifecycle(ATPortableTestContext& context);
bool ATTestAltirraModemReinitialize(ATPortableTestContext& context);
bool ATTestAltirraModemDiagnostics(ATPortableTestContext& context);
bool ATTestEmulationPhonePulseDigits(ATPortableTestContext& context);
bool ATTestDevicesModemSoundDialAndRing(ATPortableTestContext& context);
bool ATTestDevicesModemSoundKeypad(ATPortableTestContext& context);
bool ATTestDevicesModemSoundSingleTones(ATPortableTestContext& context);
bool ATTestDevicesModemSoundTrainingAndStop1(ATPortableTestContext& context);
bool ATTestDevicesModemSoundSecondaryReplacement(ATPortableTestContext& context);
bool ATTestDevicesModemSoundSpeakerAndPhase(ATPortableTestContext& context);
bool ATTestDevicesModemSoundReset(ATPortableTestContext& context);
bool ATTestDevicesModemSoundShutdown(ATPortableTestContext& context);
bool ATTestDevicesModemSoundRebind(ATPortableTestContext& context);
bool ATTestDevicesModemSoundDetach(ATPortableTestContext& context);
bool ATTestDevicesModemSoundDestruction(ATPortableTestContext& context);
bool ATTestDevicesModemSoundHookAndRelay(ATPortableTestContext& context);
bool ATTestDevicesModemSoundMixBus(ATPortableTestContext& context);
bool ATTestDevicesModemSoundInvalidKey(ATPortableTestContext& context);
bool ATTestDevicesModemSoundDataModes(ATPortableTestContext& context);
bool ATTestDevicesModemSoundDataChunking(ATPortableTestContext& context);
bool ATTestDevicesModemSoundDataStereo(ATPortableTestContext& context);
bool ATTestDevicesModemSoundDataSkippedWindow(ATPortableTestContext& context);
bool ATTestDevicesModemSoundUnscrambledPhase(ATPortableTestContext& context);
bool ATTestEmulationPhonePulseNumberAndDeadline(ATPortableTestContext& context);
bool ATTestEmulationPhonePulseInvalidDigit(ATPortableTestContext& context);
bool ATTestEmulationPhonePulseCallbackIndependentValidation(ATPortableTestContext& context);
bool ATTestEmulationPhonePulseGlitch(ATPortableTestContext& context);
bool ATTestEmulationPhonePulseGlitchDuringNumber(ATPortableTestContext& context);
bool ATTestEmulationPhonePulseFirstPickup(ATPortableTestContext& context);
bool ATTestEmulationPhonePulseRate(ATPortableTestContext& context);
bool ATTestEmulationPhonePulseHangup(ATPortableTestContext& context);
bool ATTestEmulationPhonePulseNumberLimit(ATPortableTestContext& context);
bool ATTestEmulationPhonePulseResetAndShutdown(ATPortableTestContext& context);
bool ATTestEmulationPhonePulseReinitialize(ATPortableTestContext& context);
bool ATTestEmulationPhonePulseClockWrap(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneKeypad(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneNumberAndDeadline(ATPortableTestContext& context);
bool ATTestEmulationPhoneTonePoundTerminates(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneAfterDial(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneNoiseRejection(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneShortAndHeld(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneRepeatedDigit(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneNoGap(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneChunking(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneNumberLimit(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneDisablePreservesTimeout(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneResetAndHistory(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneReinitialize(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneDestruction(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneCallbackReset(ATPortableTestContext& context);
bool ATTestEmulationPhoneToneUninitialized(ATPortableTestContext& context);
bool ATTestAltirraModemTCPOutboundFailure(ATPortableTestContext& context);
bool ATTestAltirraModemTCPInboundPeerAddress(ATPortableTestContext& context);
bool ATTestAltirraModemTCPReadBufferBackpressure(ATPortableTestContext& context);
bool ATTestAltirraModemTCPTelnetWriteCapacity(ATPortableTestContext& context);
bool ATTestAltirraModemTCPTelnetNegotiation(ATPortableTestContext& context);
bool ATTestAltirraModemTCPTelnetEscapingAndCRLF(ATPortableTestContext& context);
bool ATTestAltirraModemTCPConfigAndShutdown(ATPortableTestContext& context);
bool ATTestAltirraModemTCPIACBoundary(ATPortableTestContext& context);
bool ATTestAltirraModemTCPNVTBoundary(ATPortableTestContext& context);
bool ATTestAltirraModemTCPCRLFBoundary(ATPortableTestContext& context);
bool ATTestAltirraModemTCPDrainOnClose(ATPortableTestContext& context);
bool ATTestAltirraModemTCPReinitialize(ATPortableTestContext& context);
bool ATTestAltirraModemTCPListenerShutdown(ATPortableTestContext& context);
bool ATTestAltirraModemTCPATASCII(ATPortableTestContext& context);
bool ATTestAltirraModemTCPBinaryMode(ATPortableTestContext& context);
bool ATTestAltirraModemTCPListenTelnet(ATPortableTestContext& context);
bool ATTestAltirraModemTCPUnknownOptions(ATPortableTestContext& context);
bool ATTestAltirraModemTCPConfigDuringSubnegotiation(ATPortableTestContext& context);
bool ATTestAltirraModemTCPUrgentData(ATPortableTestContext& context);
bool ATTestAltirraModemTCPInboundIPv6(ATPortableTestContext& context);
bool ATTestAltirraModemTCPListenConflict(ATPortableTestContext& context);
bool ATTestAltirraModemTCPLogging(ATPortableTestContext& context);
bool ATTestAltirraModemTCPLocalhostLookup(ATPortableTestContext& context);
bool ATTestAltirraModemTCPListenerRestart(ATPortableTestContext& context);
bool ATTestEmulationV3021Init(ATPortableTestContext& context);
bool ATTestEmulationV3021Constructor(ATPortableTestContext& context);
bool ATTestEmulationV3021Storage(ATPortableTestContext& context);
bool ATTestEmulationV3021AddressAndData(ATPortableTestContext& context);
bool ATTestEmulationV3021BitOrder(ATPortableTestContext& context);
bool ATTestEmulationV3021Reserved(ATPortableTestContext& context);
bool ATTestEmulationV3021DebugRead(ATPortableTestContext& context);
bool ATTestEmulationV3021PartialAddress(ATPortableTestContext& context);
bool ATTestEmulationV3021PartialWrite(ATPortableTestContext& context);
bool ATTestEmulationV3021EightReadSync(ATPortableTestContext& context);
bool ATTestEmulationV3021DebugPartialAddress(ATPortableTestContext& context);
bool ATTestEmulationV3021Calendar(ATPortableTestContext& context);
bool ATTestEmulationV3021CalendarLatch(ATPortableTestContext& context);
bool ATTestEmulationV3021Weekdays(ATPortableTestContext& context);
bool ATTestEmulationV3021YearBoundary(ATPortableTestContext& context);
bool ATTestEmulationV3021ChangedFlags(ATPortableTestContext& context);
bool ATTestEmulationV3021Shadow(ATPortableTestContext& context);
bool ATTestEmulationV3021ShadowWrites(ATPortableTestContext& context);
bool ATTestEmulationV3021TimeSetLock(ATPortableTestContext& context);
bool ATTestEmulationV3021CommandBoundary(ATPortableTestContext& context);
bool ATTestEmulationV3021SaveDoesNotAdvance(ATPortableTestContext& context);
bool ATTestEmulationV3021HostClock(ATPortableTestContext& context);
bool ATTestEmulationDS1305Init(ATPortableTestContext& context);
bool ATTestEmulationDS1305Storage(ATPortableTestContext& context);
bool ATTestEmulationDS1305UserRAM(ATPortableTestContext& context);
bool ATTestEmulationDS1305BitOrder(ATPortableTestContext& context);
bool ATTestEmulationDS1305Burst(ATPortableTestContext& context);
bool ATTestEmulationDS1305RAMWrap(ATPortableTestContext& context);
bool ATTestEmulationDS1305ClockWrap(ATPortableTestContext& context);
bool ATTestEmulationDS1305Disabled(ATPortableTestContext& context);
bool ATTestEmulationDS1305AddressAbort(ATPortableTestContext& context);
bool ATTestEmulationDS1305DataAbort(ATPortableTestContext& context);
bool ATTestEmulationDS1305NoClockEdge(ATPortableTestContext& context);
bool ATTestEmulationDS1305ReadLine(ATPortableTestContext& context);
bool ATTestEmulationDS1305Clock24(ATPortableTestContext& context);
bool ATTestEmulationDS1305Clock12(ATPortableTestContext& context);
bool ATTestEmulationDS1305Calendar(ATPortableTestContext& context);
bool ATTestEmulationDS1305ClockSnapshot(ATPortableTestContext& context);
bool ATTestEmulationDS1305AlarmPreservation(ATPortableTestContext& context);
bool ATTestEmulationDS1305Registers(ATPortableTestContext& context);
bool ATTestEmulationDS1305StatusReadOnly(ATPortableTestContext& context);
bool ATTestEmulationDS1305ColdReset(ATPortableTestContext& context);
bool ATTestEmulationDS1305HostClock(ATPortableTestContext& context);
bool ATTestEmulationDS1305Diagnostics(ATPortableTestContext& context);
bool ATTestCoreBusSignalAggregation(ATPortableTestContext& context);
bool ATTestCoreBusSignalReconnect(ATPortableTestContext& context);
bool ATTestCoreBusSignalLifetime(ATPortableTestContext& context);
bool ATTestCoreBusSignalShutdown(ATPortableTestContext& context);
bool ATTestCoreVirtualStorageLoadSave(ATPortableTestContext& context);
bool ATTestCoreVirtualStorageShutdown(ATPortableTestContext& context);
bool ATTestCoreVirtualStorageReinitialize(ATPortableTestContext& context);
bool ATTestAltirraRapidusClock40MHz(ATPortableTestContext& context);
bool ATTestAltirraRapidusDestruction(ATPortableTestContext& context);
bool ATTestAltirraRapidusCPUAbort(ATPortableTestContext& context);
bool ATTestAltirraRapidusFlashColdReset(ATPortableTestContext& context);
bool ATTestAltirraRapidusFirmwareEEPROM(ATPortableTestContext& context);
bool ATTestAltirraRapidusFirmwareConfig(ATPortableTestContext& context);
bool ATTestAltirraRapidusInterfaces(ATPortableTestContext& context);
bool ATTestAltirraRapidusMappedRange(ATPortableTestContext& context);
bool ATTestAltirraRapidusColdReset(ATPortableTestContext& context);
bool ATTestAltirraRapidusFPGAConfig(ATPortableTestContext& context);
bool ATTestAltirraRapidusFPGABank(ATPortableTestContext& context);
bool ATTestAltirraRapidusPBIFirmware(ATPortableTestContext& context);
bool ATTestAltirraRapidusPBIDeselect(ATPortableTestContext& context);
bool ATTestAltirraRapidusReturn6502(ATPortableTestContext& context);
bool ATTestAltirraRapidusPBIStatus(ATPortableTestContext& context);
bool ATTestAltirraRapidusFirmwareMissing(ATPortableTestContext& context);
bool ATTestAltirraRapidusFirmwareReload(ATPortableTestContext& context);
bool ATTestAltirraRapidusFirmwareSave(ATPortableTestContext& context);
bool ATTestAltirraRapidusDiagnostics(ATPortableTestContext& context);
bool ATTestAltirraRapidusShutdown(ATPortableTestContext& context);
bool ATTestAltirraRapidusUninitialized(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskInterfaces(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskFirmware(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskMappedRange(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskStatus(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskSelection(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskControlWrites(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskReadOnly(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskReset(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskMissingServices(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskShutdown(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskUninitialized(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskInitOrder(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskCIOEntries(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskCIOMissing(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskCIOPoll(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskFirmwareCIO(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskFirmwarePoll(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskFirmwareInit(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskFirmwareIRQ(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskSIOEnable(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskSIORead(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskSIOWrite(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskSIOFirmware(ATPortableTestContext& context);
bool ATTestAltirraPBIDiskSIOGuard(ATPortableTestContext& context);
bool ATTestAltirraXELCFMappedRanges(ATPortableTestContext& context);
bool ATTestAltirraXELCFEmptyBus(ATPortableTestContext& context);
bool ATTestAltirraXELCFChildren(ATPortableTestContext& context);
bool ATTestAltirraXELCFOwnership(ATPortableTestContext& context);
bool ATTestAltirraXELCFReadWrite(ATPortableTestContext& context);
bool ATTestAltirraXELCFMultiSector(ATPortableTestContext& context);
bool ATTestAltirraXELCFReadOnly(ATPortableTestContext& context);
bool ATTestAltirraXELCFMasterSlave(ATPortableTestContext& context);
bool ATTestAltirraXELCFSlaveOnly(ATPortableTestContext& context);
bool ATTestAltirraXELCFDebugPeek(ATPortableTestContext& context);
bool ATTestAltirraXELCFResetRead(ATPortableTestContext& context);
bool ATTestAltirraXELCFResetWrite(ATPortableTestContext& context);
bool ATTestAltirraXELCFResetSelection(ATPortableTestContext& context);
bool ATTestAltirraXELCFSwapLatch(ATPortableTestContext& context);
bool ATTestAltirraXELCFSwapHeld(ATPortableTestContext& context);
bool ATTestAltirraXELCFCPU(ATPortableTestContext& context);
bool ATTestAltirraXELCFPassThrough(ATPortableTestContext& context);
bool ATTestAltirraXELCFShutdown(ATPortableTestContext& context);
bool ATTestAltirraXELCFUninitialized(ATPortableTestContext& context);
bool ATTestAltirraXELCFNoIndicators(ATPortableTestContext& context);
bool ATTestAltirraXELCFSnapshotSelection(ATPortableTestContext& context);
bool ATTestAltirraXELCFSnapshotRead(ATPortableTestContext& context);
bool ATTestAltirraXELCFSnapshotWrite(ATPortableTestContext& context);
bool ATTestAltirraXELCFSnapshotBoth(ATPortableTestContext& context);
bool ATTestAltirraXELCFSnapshotButton(ATPortableTestContext& context);
bool ATTestAltirraXELCFSnapshotStatus(ATPortableTestContext& context);
bool ATTestAltirraXELCFSnapshotNull(ATPortableTestContext& context);
bool ATTestAltirraIDEIdentify(ATPortableTestContext& context);
bool ATTestAltirraIDEIdentifyStrings(ATPortableTestContext& context);
bool ATTestAltirraIDEGeometryLarge(ATPortableTestContext& context);
bool ATTestAltirraIDEResetSignature(ATPortableTestContext& context);
bool ATTestAltirraIDEHardwareReset(ATPortableTestContext& context);
bool ATTestAltirraIDESoftwareReset(ATPortableTestContext& context);
bool ATTestAltirraIDEBusyRegisters(ATPortableTestContext& context);
bool ATTestAltirraIDEReadTiming(ATPortableTestContext& context);
bool ATTestAltirraIDEMasterSlave(ATPortableTestContext& context);
bool ATTestAltirraIDEDataPeek(ATPortableTestContext& context);
bool ATTestAltirraIDEClose(ATPortableTestContext& context);
bool ATTestAltirraIDENoIndicators(ATPortableTestContext& context);
bool ATTestAltirraIDEUninitialized(ATPortableTestContext& context);
bool ATTestAltirraIDEReadWrite(ATPortableTestContext& context);
bool ATTestAltirraIDECount256(ATPortableTestContext& context);
bool ATTestAltirraIDEMultiSector(ATPortableTestContext& context);
bool ATTestAltirraIDEReadOnly(ATPortableTestContext& context);
bool ATTestAltirraIDEOutOfRange(ATPortableTestContext& context);
bool ATTestAltirraIDEReadFailure(ATPortableTestContext& context);
bool ATTestAltirraIDEWriteFailure(ATPortableTestContext& context);
bool ATTestAltirraIDECHS(ATPortableTestContext& context);
bool ATTestAltirraIDECHSInvalid(ATPortableTestContext& context);
bool ATTestAltirraIDEMultipleMode(ATPortableTestContext& context);
bool ATTestAltirraIDEFeatures(ATPortableTestContext& context);
bool ATTestAltirraIDEDiagnostics(ATPortableTestContext& context);
bool ATTestAltirraIDEDebugSectors(ATPortableTestContext& context);
bool ATTestAltirraIDEFlushTimer(ATPortableTestContext& context);
bool ATTestAltirraIDESnapshotRegisters(ATPortableTestContext& context);
bool ATTestAltirraIDESnapshotGeometry(ATPortableTestContext& context);
bool ATTestAltirraIDESnapshotReadBuffer(ATPortableTestContext& context);
bool ATTestAltirraIDESnapshotWriteBuffer(ATPortableTestContext& context);
bool ATTestAltirraIDESnapshotReadOnly(ATPortableTestContext& context);
bool ATTestAltirraIDESnapshotMalformed(ATPortableTestContext& context);
bool ATTestAltirraIDESnapshotReadBusy(ATPortableTestContext& context);
bool ATTestAltirraIDESnapshotWriteBusy(ATPortableTestContext& context);
bool ATTestAltirraIDESnapshotStatus(ATPortableTestContext& context);
bool ATTestAltirraIDESnapshotSoftReset(ATPortableTestContext& context);
bool ATTestAltirraIDESnapshotHardwareReset(ATPortableTestContext& context);
bool ATTestAltirraIDESnapshotNull(ATPortableTestContext& context);
bool ATTestAltirraMIOSettings(ATPortableTestContext& context);
bool ATTestAltirraMIOMappedRanges(ATPortableTestContext& context);
bool ATTestAltirraMIOFirmwareBanks(ATPortableTestContext& context);
bool ATTestAltirraMIOFirmwareDecode(ATPortableTestContext& context);
bool ATTestAltirraMIOFirmwareEPROM(ATPortableTestContext& context);
bool ATTestAltirraMIOFirmwareReload(ATPortableTestContext& context);
bool ATTestAltirraMIOFirmwareMissing(ATPortableTestContext& context);
bool ATTestAltirraMIORAM(ATPortableTestContext& context);
bool ATTestAltirraMIORAMEnable(ATPortableTestContext& context);
bool ATTestAltirraMIORAMReset(ATPortableTestContext& context);
bool ATTestAltirraMIORegisterAliases(ATPortableTestContext& context);
bool ATTestAltirraMIOPassThrough(ATPortableTestContext& context);
bool ATTestAltirraMIOCPU(ATPortableTestContext& context);
bool ATTestAltirraMIOShutdown(ATPortableTestContext& context);
bool ATTestAltirraMIOUninitialized(ATPortableTestContext& context);
bool ATTestAltirraMIOSerialStatus(ATPortableTestContext& context);
bool ATTestAltirraMIOSerialControls(ATPortableTestContext& context);
bool ATTestAltirraMIOSerialTX(ATPortableTestContext& context);
bool ATTestAltirraMIOSerialRX(ATPortableTestContext& context);
bool ATTestAltirraMIOSerialReadReady(ATPortableTestContext& context);
bool ATTestAltirraMIOSerialFrame(ATPortableTestContext& context);
bool ATTestAltirraMIOPrinter(ATPortableTestContext& context);
bool ATTestAltirraMIOPrinterFallback(ATPortableTestContext& context);
bool ATTestAltirraMIOPrinterIRQ(ATPortableTestContext& context);
bool ATTestAltirraMIOIRQOverlap(ATPortableTestContext& context);
bool ATTestAltirraMIOSCSICapacity(ATPortableTestContext& context);
bool ATTestAltirraMIOSCSIReadWrite(ATPortableTestContext& context);
bool ATTestAltirraMIOSCSIMultiBlock(ATPortableTestContext& context);
bool ATTestAltirraSCSIDiskMultiBlock(ATPortableTestContext& context);
bool ATTestAltirraMIOSCSIReadOnly(ATPortableTestContext& context);
bool ATTestAltirraMIOSCSIRemove(ATPortableTestContext& context);
bool ATTestAltirraMIOSCSIOwnership(ATPortableTestContext& context);
bool ATTestAltirraMIOSCSIReset(ATPortableTestContext& context);
bool ATTestAltirraMIOSCSIDebugReads(ATPortableTestContext& context);
bool ATTestAltirraMIOSCSIHotDetach(ATPortableTestContext& context);
bool ATTestAltirraMIOSCSIDeferredHandshake(ATPortableTestContext& context);
bool ATTestAltirraMIOSnapshotMemory(ATPortableTestContext& context);
bool ATTestAltirraMIOSnapshotROM(ATPortableTestContext& context);
bool ATTestAltirraMIOSnapshotRAMEnable(ATPortableTestContext& context);
bool ATTestAltirraMIOSnapshotTX(ATPortableTestContext& context);
bool ATTestAltirraMIOSnapshotRX(ATPortableTestContext& context);
bool ATTestAltirraMIOSnapshotPrinterIRQ(ATPortableTestContext& context);
bool ATTestAltirraMIOSnapshotPrinterLatch(ATPortableTestContext& context);
bool ATTestAltirraMIOSnapshotSerialInputs(ATPortableTestContext& context);
bool ATTestAltirraMIOSnapshotSCSIRecovery(ATPortableTestContext& context);
bool ATTestAltirraMIOSnapshotNull(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSettings(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxMappedRanges(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFirmwareBanks(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFirmwareRotation(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFirmwareReload(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFirmwareMissing(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxRAM(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxRAMLiveSettings(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxRAMReset(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxRegisterAliases(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxPassThrough(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxCPU(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxButtons(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxButtonOverlap(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxShutdown(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxUninitialized(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSerialStatus(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSerialControls(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSerialTX(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSerialRX(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSerialReadReady(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSerialFrame(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxIRQOverlap(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxPrinter(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxPrinterFallback(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSCSICapacity(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSCSIReadWrite(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSCSIReadOnly(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSCSIRemove(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSCSIOwnership(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSCSIReset(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSCSIHotDetach(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSCSIBlockSettings(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyBridge(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSCSILifecycle(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSnapshotMemory(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSnapshotTimer(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSnapshotTX(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSnapshotRX(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSnapshotButtons(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSnapshotPrinter(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSnapshotSCSIRecovery(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxSnapshotNull(ATPortableTestContext& context);
bool ATTestEmulationACIA6551RegisterAliases(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Transmit(ATPortableTestContext& context);
bool ATTestEmulationACIA6551TransmitBuffer(ATPortableTestContext& context);
bool ATTestEmulationACIA6551TransmitIRQ(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Receive(ATPortableTestContext& context);
bool ATTestEmulationACIA6551ReceiveIRQMask(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Acknowledge(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Overrun(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Framing(ATPortableTestContext& context);
bool ATTestEmulationACIA6551BaudRates(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Formats(ATPortableTestContext& context);
bool ATTestEmulationACIA6551FormatDuringFrame(ATPortableTestContext& context);
bool ATTestEmulationACIA6551ControlLines(ATPortableTestContext& context);
bool ATTestEmulationACIA6551DTR(ATPortableTestContext& context);
bool ATTestEmulationACIA6551ModemLatch(ATPortableTestContext& context);
bool ATTestEmulationACIA6551ModemMask(ATPortableTestContext& context);
bool ATTestEmulationACIA6551ProgramReset(ATPortableTestContext& context);
bool ATTestEmulationACIA6551ReceiveBusy(ATPortableTestContext& context);
bool ATTestEmulationACIA6551ReceiveQueue(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Poll(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Shutdown(ATPortableTestContext& context);
bool ATTestEmulationACIA6551CallbackReset(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Loopback(ATPortableTestContext& context);
bool ATTestEmulationACIA6551SnapshotTX(ATPortableTestContext& context);
bool ATTestEmulationACIA6551SnapshotRX(ATPortableTestContext& context);
bool ATTestEmulationACIA6551SnapshotPoll(ATPortableTestContext& context);
bool ATTestEmulationACIA6551SnapshotPins(ATPortableTestContext& context);
bool ATTestEmulationACIA6551CTS(ATPortableTestContext& context);
bool ATTestEmulationACIA6551ExternalClock(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Parity(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Echo(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Break(ATPortableTestContext& context);
bool ATTestEmulationACIA6551SnapshotEcho(ATPortableTestContext& context);
bool ATTestEmulationACIA6551SnapshotModem(ATPortableTestContext& context);
bool ATTestEmulationACIA6551CallbackQueue(ATPortableTestContext& context);
bool ATTestEmulationACIA6551Duplex(ATPortableTestContext& context);
bool ATTestEmulationACIA6551UnwiredModem(ATPortableTestContext& context);
bool ATTestEmulationVIATimer2Counter(ATPortableTestContext& context);
bool ATTestEmulationVIATimer2Interrupt(ATPortableTestContext& context);
bool ATTestEmulationVIATimer2Reload(ATPortableTestContext& context);
bool ATTestEmulationVIATimer2Pulse(ATPortableTestContext& context);
bool ATTestEmulationVIATimer2PulsePins(ATPortableTestContext& context);
bool ATTestEmulationVIATimer2Modes(ATPortableTestContext& context);
bool ATTestEmulationVIATimer2InterruptOR(ATPortableTestContext& context);
bool ATTestEmulationVIATimer2Reset(ATPortableTestContext& context);
bool ATTestEmulationVIATimer2Snapshot(ATPortableTestContext& context);
bool ATTestEmulationVIATimer2SerialDivider(ATPortableTestContext& context);
bool ATTestEmulationVIATimer2DividerModes(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftDisabled(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftExternalOutput(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftExternalInput(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftExternalContinuous(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftInternalOutput(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftInternalInput(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftSampleTiming(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftReadRestart(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftWriteRestart(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftFreeRun(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftPinOwnership(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftCB1Interrupt(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftLoopback(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftTimerIRQ(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftReset(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftSnapshot(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftPendingSample(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftClockChanges(ATPortableTestContext& context);
bool ATTestEmulationVIAShiftDividerResume(ATPortableTestContext& context);
bool ATTestEmulationVIATimer1FreeRun(ATPortableTestContext& context);
bool ATTestEmulationVIAResetShutdown(ATPortableTestContext& context);
bool ATTestEmulationVIASnapshot(ATPortableTestContext& context);
bool ATTestEmulationVIATimerSnapshot(ATPortableTestContext& context);
bool ATTestEmulationVIAInterruptMask(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyInterfaces(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyFirmware(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyCPU(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyMemory(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppySettings(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyMappings(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyHandshake(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyIRQ(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyStatus(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyRegisterAliases(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyReset(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyDebug(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxFloppyShutdown(ATPortableTestContext& context);
bool ATTestEmulationCRTCInitReset(ATPortableTestContext& context);
bool ATTestEmulationRTCMCP7951XSRAM(ATPortableTestContext& context);
bool ATTestEmulationRTCMCP7951XPersistence(ATPortableTestContext& context);
bool ATTestEmulationRTCMCP7951XEEPROM(ATPortableTestContext& context);
bool ATTestEmulationRTCMCP7951XStatus(ATPortableTestContext& context);
bool ATTestEmulationRTCMCP7951XIDMemory(ATPortableTestContext& context);
bool ATTestEmulationRTCMCP7951XClock(ATPortableTestContext& context);
bool ATTestEmulationCRTCRegisterMasks(ATPortableTestContext& context);
bool ATTestEmulationCRTCScanRates(ATPortableTestContext& context);
bool ATTestEmulationCRTCDirtyFlags(ATPortableTestContext& context);
bool ATTestEmulationCRTCDisplayInfo(ATPortableTestContext& context);
bool ATTestEmulationCRTCCursorGeometry(ATPortableTestContext& context);
bool ATTestEmulationCRTCCursorBlinkModes(ATPortableTestContext& context);
bool ATTestEmulationCRTCCursorResetClearsInfo(ATPortableTestContext& context);
bool ATTestEmulationCRTCCursorRasterRanges(ATPortableTestContext& context);
bool ATTestEmulationCRTCTransparentAddress(ATPortableTestContext& context);
bool ATTestEmulationCRTCVBlankBoundaries(ATPortableTestContext& context);
bool ATTestEmulationCRTCTranspLatchBoundaries(ATPortableTestContext& context);
bool ATTestEmulationRIOTPorts(ATPortableTestContext& context);
bool ATTestEmulationRIOTRegisterAliases(ATPortableTestContext& context);
bool ATTestEmulationRIOTTimerPrescalers(ATPortableTestContext& context);
bool ATTestEmulationRIOTCounterReads(ATPortableTestContext& context);
bool ATTestEmulationRIOTTimerIRQ(ATPortableTestContext& context);
bool ATTestEmulationRIOTEdgeIRQ(ATPortableTestContext& context);
bool ATTestEmulationRIOTEdgeDrive(ATPortableTestContext& context);
bool ATTestEmulationRIOTReset(ATPortableTestContext& context);
bool ATTestEmulationRIOTShutdown(ATPortableTestContext& context);
bool ATTestEmulationRIOTMixedIRQ(ATPortableTestContext& context);
bool ATTestAltirraPrinter820Interfaces(ATPortableTestContext& context);
bool ATTestAltirraPrinter820Firmware(ATPortableTestContext& context);
bool ATTestAltirraPrinter820CPU(ATPortableTestContext& context);
bool ATTestAltirraPrinter820Memory(ATPortableTestContext& context);
bool ATTestAltirraPrinter820ROMAliases(ATPortableTestContext& context);
bool ATTestAltirraPrinter820PrinterSpec(ATPortableTestContext& context);
bool ATTestAltirraPrinter820Pins(ATPortableTestContext& context);
bool ATTestAltirraPrinter820PinEdges(ATPortableTestContext& context);
bool ATTestAltirraPrinter820PortAliases(ATPortableTestContext& context);
bool ATTestAltirraPrinter820HeadPositions(ATPortableTestContext& context);
bool ATTestAltirraPrinter820MotorHold(ATPortableTestContext& context);
bool ATTestAltirraPrinter820MotorResume(ATPortableTestContext& context);
bool ATTestAltirraPrinter820PrintReady(ATPortableTestContext& context);
bool ATTestAltirraPrinter820PaperFeed(ATPortableTestContext& context);
bool ATTestAltirraPrinter820ResetMotor(ATPortableTestContext& context);
bool ATTestAltirraPrinter820RIOTTimer(ATPortableTestContext& context);
bool ATTestAltirraPrinter820ReceiveIdle(ATPortableTestContext& context);
bool ATTestAltirraPrinter820ReceiveBits(ATPortableTestContext& context);
bool ATTestAltirraPrinter820ReceiveTruncate(ATPortableTestContext& context);
bool ATTestAltirraPrinter820ReceiveReset(ATPortableTestContext& context);
bool ATTestAltirraPrinter820ZeroRate(ATPortableTestContext& context);
bool ATTestAltirraPrinter820Transmit(ATPortableTestContext& context);
bool ATTestAltirraPrinter820RoundTrip(ATPortableTestContext& context);
bool ATTestAltirraPrinter820CommandReset(ATPortableTestContext& context);
bool ATTestAltirraPrinter820Ready(ATPortableTestContext& context);
bool ATTestAltirraPrinter820DebugHistory(ATPortableTestContext& context);
bool ATTestAltirraPrinter820DebugCalls(ATPortableTestContext& context);
bool ATTestAltirraPrinter820ResetShutdown(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029Interfaces(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029Firmware(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029CPU(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029ROMBanks(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029Memory(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029Ports(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029PrinterSpec(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029MotionHold(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029HeadHome(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029RetractCancel(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029RetractReset(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029DotWaveform(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029DotCounter(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029DotCounterStop(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029DotCounterReset(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029PaperForward(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029PaperReverse(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029PaperPower(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029PinColumns(ATPortableTestContext& context);
bool ATTestAltirraPrinter1029PinGap(ATPortableTestContext& context);
bool ATTestCoProc8048State(ATPortableTestContext& context);
bool ATTestCoProc8048RegisterBanks(ATPortableTestContext& context);
bool ATTestCoProc8048CounterEdges(ATPortableTestContext& context);
bool ATTestCoProc8048CounterStop(ATPortableTestContext& context);
bool ATTestCoProc8048CounterResume(ATPortableTestContext& context);
bool ATTestCoProc8048CounterIRQ(ATPortableTestContext& context);
bool ATTestCoProc8048TimerSwitch(ATPortableTestContext& context);
bool ATTestCoProc8048Reset(ATPortableTestContext& context);
bool ATTestCoProc8048ROMWrap(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025Interfaces(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025Firmware(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025CPU(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025ROMMirrors(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025ExternalRAM(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025Ports(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025PrinterSpec(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025Pins(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025HeadSteps(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025HeadInterpolation(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025HeadHome(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025PaperFeed(ATPortableTestContext& context);
bool ATTestAltirraPrinter1025FeedWrap(ATPortableTestContext& context);
bool ATTestAltirra815Interfaces(ATPortableTestContext& context);
bool ATTestAltirra815Settings(ATPortableTestContext& context);
bool ATTestAltirra815Firmware(ATPortableTestContext& context);
bool ATTestAltirra815CPU(ATPortableTestContext& context);
bool ATTestAltirra815Memory(ATPortableTestContext& context);
bool ATTestAltirra815Geometry(ATPortableTestContext& context);
bool ATTestAltirra815DebugHistory(ATPortableTestContext& context);
bool ATTestAltirra815DriveIDs(ATPortableTestContext& context);
bool ATTestAltirra815Motors(ATPortableTestContext& context);
bool ATTestAltirra815Steppers(ATPortableTestContext& context);
bool ATTestAltirra815RIOTTimers(ATPortableTestContext& context);
bool ATTestAltirra815WriteProtect(ATPortableTestContext& context);
bool ATTestAltirra815SSDARegisters(ATPortableTestContext& context);
bool ATTestAltirra815ReceiveClock(ATPortableTestContext& context);
bool ATTestAltirra815FIFO(ATPortableTestContext& context);
bool ATTestAltirra815MotorStop(ATPortableTestContext& context);
bool ATTestAltirra815ReadSector(ATPortableTestContext& context);
bool ATTestAltirra815ReadInverted(ATPortableTestContext& context);
bool ATTestAltirra815WriteSector(ATPortableTestContext& context);
bool ATTestAltirra815WriteInverted(ATPortableTestContext& context);
bool ATTestAltirra815FormatTrack(ATPortableTestContext& context);
bool ATTestAltirra815FormatGeometry(ATPortableTestContext& context);
bool ATTestAltirra815FormatProtection(ATPortableTestContext& context);
bool ATTestAltirra815CrossDriveWrite(ATPortableTestContext& context);
bool ATTestAltirra815WriteBounds(ATPortableTestContext& context);
bool ATTestAltirra815MediaInvalidation(ATPortableTestContext& context);
bool ATTestAltirra815SIOReceive(ATPortableTestContext& context);
bool ATTestAltirra815SIOTransmit(ATPortableTestContext& context);
bool ATTestAltirra815CommandReset(ATPortableTestContext& context);
bool ATTestAltirra815Audio(ATPortableTestContext& context);
bool ATTestAltirra815ResetShutdown(ATPortableTestContext& context);
bool ATTestAltirra815ReloadTrace(ATPortableTestContext& context);
bool ATTestAltirraATR8000Interfaces(ATPortableTestContext& context);
bool ATTestAltirraATR8000Settings(ATPortableTestContext& context);
bool ATTestAltirraATR8000SparseSlots(ATPortableTestContext& context);
bool ATTestAltirraATR8000Firmware(ATPortableTestContext& context);
bool ATTestAltirraATR8000CPU(ATPortableTestContext& context);
bool ATTestAltirraATR8000Memory(ATPortableTestContext& context);
bool ATTestAltirraATR8000ROMBank(ATPortableTestContext& context);
bool ATTestAltirraATR8000DebugHistory(ATPortableTestContext& context);
bool ATTestAltirraATR8000Selection(ATPortableTestContext& context);
bool ATTestAltirraATR8000MultiSelect(ATPortableTestContext& context);
bool ATTestAltirraATR8000ReadSector(ATPortableTestContext& context);
bool ATTestAltirraATR8000WriteSector(ATPortableTestContext& context);
bool ATTestAltirraATR8000Side(ATPortableTestContext& context);
bool ATTestAltirraATR8000Seek(ATPortableTestContext& context);
bool ATTestAltirraATR8000WriteProtect(ATPortableTestContext& context);
bool ATTestAltirraATR8000MediaChange(ATPortableTestContext& context);
bool ATTestAltirraATR8000Clock(ATPortableTestContext& context);
bool ATTestAltirraATR8000CTCIRQ(ATPortableTestContext& context);
bool ATTestAltirraATR8000HALTNMI(ATPortableTestContext& context);
bool ATTestAltirraATR8000SIOReceive(ATPortableTestContext& context);
bool ATTestAltirraATR8000SIOTransmit(ATPortableTestContext& context);
bool ATTestAltirraATR8000CommandReset(ATPortableTestContext& context);
bool ATTestAltirraATR8000Audio(ATPortableTestContext& context);
bool ATTestAltirraATR8000SerialStatus(ATPortableTestContext& context);
bool ATTestAltirraATR8000SerialTransmit(ATPortableTestContext& context);
bool ATTestAltirraATR8000SerialReceive(ATPortableTestContext& context);
bool ATTestAltirraATR8000SerialDetach(ATPortableTestContext& context);
bool ATTestAltirraATR8000Printer(ATPortableTestContext& context);
bool ATTestAltirraATR8000PrinterChild(ATPortableTestContext& context);
bool ATTestAltirraATR8000ResetShutdown(ATPortableTestContext& context);
bool ATTestEmuCTCTimer(ATPortableTestContext& context);
bool ATTestEmuCTCExternalTrigger(ATPortableTestContext& context);
bool ATTestEmuCTCCounter(ATPortableTestContext& context);
bool ATTestEmuCTCZeroConstant(ATPortableTestContext& context);
bool ATTestEmuCTCCascade(ATPortableTestContext& context);
bool ATTestEmuCTCPriority(ATPortableTestContext& context);
bool ATTestEmuCTCResetPending(ATPortableTestContext& context);
bool ATTestEmuCTCEdges(ATPortableTestContext& context);
bool ATTestAltirraPercomInterfaces(ATPortableTestContext& context);
bool ATTestAltirraPercomSettings(ATPortableTestContext& context);
bool ATTestAltirraPercomSparseSlots(ATPortableTestContext& context);
bool ATTestAltirraPercomFirmware(ATPortableTestContext& context);
bool ATTestAltirraPercomCPU(ATPortableTestContext& context);
bool ATTestAltirraPercomMemory(ATPortableTestContext& context);
bool ATTestAltirraPercomRegisters(ATPortableTestContext& context);
bool ATTestAltirraPercomDebugHistory(ATPortableTestContext& context);
bool ATTestAltirraPercomSelection(ATPortableTestContext& context);
bool ATTestAltirraPercomReadSector(ATPortableTestContext& context);
bool ATTestAltirraPercomWriteSector(ATPortableTestContext& context);
bool ATTestAltirraPercomSide(ATPortableTestContext& context);
bool ATTestAltirraPercomSeek(ATPortableTestContext& context);
bool ATTestAltirraPercomPositions(ATPortableTestContext& context);
bool ATTestAltirraPercomMediaChange(ATPortableTestContext& context);
bool ATTestAltirraPercomWriteProtect(ATPortableTestContext& context);
bool ATTestAltirraPercomSerial(ATPortableTestContext& context);
bool ATTestAltirraPercomCTS(ATPortableTestContext& context);
bool ATTestAltirraPercomFIRQ(ATPortableTestContext& context);
bool ATTestAltirraPercomIRQ(ATPortableTestContext& context);
bool ATTestAltirraPercomWatchdog(ATPortableTestContext& context);
bool ATTestAltirraPercomAudio(ATPortableTestContext& context);
bool ATTestAltirraPercomPrinter(ATPortableTestContext& context);
bool ATTestAltirraPercomPrinterChild(ATPortableTestContext& context);
bool ATTestAltirraPercomPrinterReset(ATPortableTestContext& context);
bool ATTestAltirraPercomDualFDC(ATPortableTestContext& context);
bool ATTestAltirraPercomClock(ATPortableTestContext& context);
bool ATTestAltirraPercomResetShutdown(ATPortableTestContext& context);
bool ATTestAltirraAMDCInterfaces(ATPortableTestContext& context);
bool ATTestAltirraAMDCSettings(ATPortableTestContext& context);
bool ATTestAltirraAMDCSparseSlots(ATPortableTestContext& context);
bool ATTestAltirraAMDCFirmware(ATPortableTestContext& context);
bool ATTestAltirraAMDCCPU(ATPortableTestContext& context);
bool ATTestAltirraAMDCMemory(ATPortableTestContext& context);
bool ATTestAltirraAMDCSwitches(ATPortableTestContext& context);
bool ATTestAltirraAMDCDebugHistory(ATPortableTestContext& context);
bool ATTestAltirraAMDCSelection(ATPortableTestContext& context);
bool ATTestAltirraAMDCReadSector(ATPortableTestContext& context);
bool ATTestAltirraAMDCWriteSector(ATPortableTestContext& context);
bool ATTestAltirraAMDCSide(ATPortableTestContext& context);
bool ATTestAltirraAMDCSeek(ATPortableTestContext& context);
bool ATTestAltirraAMDCPositions(ATPortableTestContext& context);
bool ATTestAltirraAMDCMediaChange(ATPortableTestContext& context);
bool ATTestAltirraAMDCWriteProtect(ATPortableTestContext& context);
bool ATTestAltirraAMDCACIA(ATPortableTestContext& context);
bool ATTestAltirraAMDCEcho(ATPortableTestContext& context);
bool ATTestAltirraAMDCRates(ATPortableTestContext& context);
bool ATTestAltirraAMDCCTS(ATPortableTestContext& context);
bool ATTestAltirraAMDCFIRQ(ATPortableTestContext& context);
bool ATTestAltirraAMDCWatchdog(ATPortableTestContext& context);
bool ATTestAltirraAMDCAudio(ATPortableTestContext& context);
bool ATTestAltirraAMDCResetShutdown(ATPortableTestContext& context);
bool ATTestEmuACIA6850Reset(ATPortableTestContext& context);
bool ATTestEmuACIA6850Transmit(ATPortableTestContext& context);
bool ATTestEmuACIA6850ResetPending(ATPortableTestContext& context);
bool ATTestEmuACIA6850Receive(ATPortableTestContext& context);
bool ATTestEmuACIA6850Rates(ATPortableTestContext& context);
bool ATTestEmuACIA6850IRQ(ATPortableTestContext& context);
bool ATTestAltirraIndusGTInterfaces(ATPortableTestContext& context);
bool ATTestAltirraIndusGTSettings(ATPortableTestContext& context);
bool ATTestAltirraIndusGTFirmware(ATPortableTestContext& context);
bool ATTestAltirraIndusGTCPU(ATPortableTestContext& context);
bool ATTestAltirraIndusGTMemory(ATPortableTestContext& context);
bool ATTestAltirraIndusGTExtendedRAM(ATPortableTestContext& context);
bool ATTestAltirraIndusGTButtons(ATPortableTestContext& context);
bool ATTestAltirraIndusGTButtonMacros(ATPortableTestContext& context);
bool ATTestAltirraIndusGTStatus(ATPortableTestContext& context);
bool ATTestAltirraIndusGTLED(ATPortableTestContext& context);
bool ATTestAltirraIndusGTStepper(ATPortableTestContext& context);
bool ATTestAltirraIndusGTMotorAudio(ATPortableTestContext& context);
bool ATTestAltirraIndusGTSpeaker(ATPortableTestContext& context);
bool ATTestAltirraIndusGTGeometry(ATPortableTestContext& context);
bool ATTestAltirraIndusGTDebugHistory(ATPortableTestContext& context);
bool ATTestAltirraIndusGTIRQ(ATPortableTestContext& context);
bool ATTestAltirraIndusGTReadSector(ATPortableTestContext& context);
bool ATTestAltirraIndusGTWriteSector(ATPortableTestContext& context);
bool ATTestAltirraIndusGTWriteProtect(ATPortableTestContext& context);
bool ATTestAltirraIndusGTSerial(ATPortableTestContext& context);
bool ATTestAltirraIndusGTReceiveClock(ATPortableTestContext& context);
bool ATTestAltirraIndusGTDiskChange(ATPortableTestContext& context);
bool ATTestAltirraIndusGTTiming(ATPortableTestContext& context);
bool ATTestAltirraIndusGTResetShutdown(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFInterfaces(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFSettings(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFFirmware(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFROMBanks(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFCPU(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFMemory(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFRegisters(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFLED(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFGeometry(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFDebugTrace(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFReadSector(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFWriteSector(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFSide(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFStepper(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFReady(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFSerial(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFTiming(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFAudio(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFDiskChange(ATPortableTestContext& context);
bool ATTestAltirraSpeedyXFResetShutdown(ATPortableTestContext& context);
bool ATTestAltirraFullDriveVariants(ATPortableTestContext& context);
bool ATTestAltirraFullDriveSettings(ATPortableTestContext& context);
bool ATTestAltirraFullDriveFirmware(ATPortableTestContext& context);
bool ATTestAltirraFullDriveCompactFirmware(ATPortableTestContext& context);
bool ATTestAltirraFullDriveButtons(ATPortableTestContext& context);
bool ATTestAltirraFullDriveGeometry(ATPortableTestContext& context);
bool ATTestAltirraFullDriveDebug(ATPortableTestContext& context);
bool ATTestAltirraFullDriveTrace(ATPortableTestContext& context);
bool ATTestAltirraFullDriveBaseMemory(ATPortableTestContext& context);
bool ATTestAltirraFullDriveExpandedRAM(ATPortableTestContext& context);
bool ATTestAltirraFullDriveHappyBanks(ATPortableTestContext& context);
bool ATTestAltirraFullDriveArchiverBanks(ATPortableTestContext& context);
bool ATTestAltirraFullDriveTurboBanks(ATPortableTestContext& context);
bool ATTestAltirraFullDriveHappyMirrors(ATPortableTestContext& context);
bool ATTestAltirraFullDriveBitWriterRAM(ATPortableTestContext& context);
bool ATTestAltirraFullDriveBitWriterTrack(ATPortableTestContext& context);
bool ATTestAltirraFullDriveReadSector(ATPortableTestContext& context);
bool ATTestAltirraFullDriveWriteSector(ATPortableTestContext& context);
bool ATTestAltirraFullDriveStepper(ATPortableTestContext& context);
bool ATTestAltirraFullDriveDensityMotor(ATPortableTestContext& context);
bool ATTestAltirraFullDriveDiskChange(ATPortableTestContext& context);
bool ATTestAltirraFullDriveSerial(ATPortableTestContext& context);
bool ATTestAltirraFullDriveTiming(ATPortableTestContext& context);
bool ATTestAltirraFullDriveResetShutdown(ATPortableTestContext& context);
bool ATTestAltirraXF551Interfaces(ATPortableTestContext& context);
bool ATTestAltirraXF551Settings(ATPortableTestContext& context);
bool ATTestAltirraXF551Firmware(ATPortableTestContext& context);
bool ATTestAltirraXF551CPU(ATPortableTestContext& context);
bool ATTestAltirraXF551ROMBanks(ATPortableTestContext& context);
bool ATTestAltirraXF551Registers(ATPortableTestContext& context);
bool ATTestAltirraXF551Geometry(ATPortableTestContext& context);
bool ATTestAltirraXF551Debug(ATPortableTestContext& context);
bool ATTestAltirraXF551ReadSector(ATPortableTestContext& context);
bool ATTestAltirraXF551WriteSector(ATPortableTestContext& context);
bool ATTestAltirraXF551Side(ATPortableTestContext& context);
bool ATTestAltirraXF551WriteProtect(ATPortableTestContext& context);
bool ATTestAltirraXF551DiskChange(ATPortableTestContext& context);
bool ATTestAltirraXF551SerialReceive(ATPortableTestContext& context);
bool ATTestAltirraXF551SerialTransmit(ATPortableTestContext& context);
bool ATTestAltirraXF551Command(ATPortableTestContext& context);
bool ATTestAltirraXF551Audio(ATPortableTestContext& context);
bool ATTestAltirraXF551ResetShutdown(ATPortableTestContext& context);
bool ATTestAltirraFDCRegisters(ATPortableTestContext& context);
bool ATTestAltirraFDCTypes(ATPortableTestContext& context);
bool ATTestAltirraFDCTiming(ATPortableTestContext& context);
bool ATTestAltirraFDCSensors(ATPortableTestContext& context);
bool ATTestAltirraFDCIndexMotor(ATPortableTestContext& context);
bool ATTestAltirraFDCForceInterrupt(ATPortableTestContext& context);
bool ATTestAltirraFDCReset(ATPortableTestContext& context);
bool ATTestAltirraFDCTrace(ATPortableTestContext& context);
bool ATTestAltirraFDCReadFM(ATPortableTestContext& context);
bool ATTestAltirraFDCReadMFM(ATPortableTestContext& context);
bool ATTestAltirraFDCWriteFM(ATPortableTestContext& context);
bool ATTestAltirraFDCWriteMFM(ATPortableTestContext& context);
bool ATTestAltirraFDCBootSectors(ATPortableTestContext& context);
bool ATTestAltirraFDCSideMapping(ATPortableTestContext& context);
bool ATTestAltirraFDCAddress(ATPortableTestContext& context);
bool ATTestAltirraFDCErrorSectors(ATPortableTestContext& context);
bool ATTestAltirraFDCWeakSectors(ATPortableTestContext& context);
bool ATTestAltirraFDCWriteProtect(ATPortableTestContext& context);
bool ATTestAltirraFDCReadLostData(ATPortableTestContext& context);
bool ATTestAltirraFDCWriteLostData(ATPortableTestContext& context);
bool ATTestAltirraFDCReadTrack(ATPortableTestContext& context);
bool ATTestAltirraFDCWriteTrack(ATPortableTestContext& context);
bool ATTestAltirraFDCPersistence(ATPortableTestContext& context);
bool ATTestAltirraFDCCPU(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseBytes(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseByteWrap(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseBits(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseBitFraming(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseBitReset(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseCommands(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseCommandWrap(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseCommandSupersede(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseChange(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseChangeReset(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseFirmware(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseAudio(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseWire(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseTargetMemory(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseTargetHistory(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseTargetTiming(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseTargetSteps(ATPortableTestContext& context);
bool ATTestAltirraDriveBaseTargetLifecycle(ATPortableTestContext& context);
bool ATTestAltirraPCLinkNames(ATPortableTestContext& context);
bool ATTestAltirraPCLinkPaths(ATPortableTestContext& context);
bool ATTestAltirraPCLinkDirEntry(ATPortableTestContext& context);
bool ATTestAltirraPCLinkFile(ATPortableTestContext& context);
bool ATTestAltirraPCLinkFileState(ATPortableTestContext& context);
bool ATTestAltirraPCLinkDirHandle(ATPortableTestContext& context);
bool ATTestAltirraPCLinkProtocol(ATPortableTestContext& context);
bool ATTestAltirraPCLinkTransfer(ATPortableTestContext& context);
bool ATTestAltirraPCLinkAppend(ATPortableTestContext& context);
bool ATTestAltirraPCLinkDirectory(ATPortableTestContext& context);
bool ATTestAltirraPCLinkNavigation(ATPortableTestContext& context);
bool ATTestAltirraPCLinkMutation(ATPortableTestContext& context);
bool ATTestAltirraPCLinkAttributes(ATPortableTestContext& context);
bool ATTestAltirraPCLinkHandles(ATPortableTestContext& context);
bool ATTestAltirraPCLinkSettings(ATPortableTestContext& context);
bool ATTestAltirraPCLinkLifecycle(ATPortableTestContext& context);
bool ATTestAltirraPCLinkSerial(ATPortableTestContext& context);
bool ATTestAltirraPCLinkCPU(ATPortableTestContext& context);
bool ATTestAltirraHostParsing(ATPortableTestContext& context);
bool ATTestAltirraHostWildcards(ATPortableTestContext& context);
bool ATTestAltirraHostSettings(ATPortableTestContext& context);
bool ATTestAltirraHostBinary(ATPortableTestContext& context);
bool ATTestAltirraHostPermissions(ATPortableTestContext& context);
bool ATTestAltirraHostText(ATPortableTestContext& context);
bool ATTestAltirraHostDirectory(ATPortableTestContext& context);
bool ATTestAltirraHostNavigation(ATPortableTestContext& context);
bool ATTestAltirraHostMutation(ATPortableTestContext& context);
bool ATTestAltirraHostLongNames(ATPortableTestContext& context);
bool ATTestAltirraHostAliases(ATPortableTestContext& context);
bool ATTestAltirraHostPositions(ATPortableTestContext& context);
bool ATTestAltirraHostOpenFailures(ATPortableTestContext& context);
bool ATTestAltirraHostNativeErrors(ATPortableTestContext& context);
bool ATTestAltirraHostLifecycle(ATPortableTestContext& context);
bool ATTestAltirraHostCPU(ATPortableTestContext& context);
bool ATTestAltirraIDERawImage(ATPortableTestContext& context);
bool ATTestAltirraIDEPhysicalDiskPaths(ATPortableTestContext& context);
bool ATTestAltirraBrowserCIOContract(ATPortableTestContext& context);
bool ATTestAltirraBrowserFragmentedURL(ATPortableTestContext& context);
bool ATTestAltirraBrowserSchemesAndCharacters(ATPortableTestContext& context);
bool ATTestAltirraBrowserLongURLRecovery(ATPortableTestContext& context);
bool ATTestAltirraBrowserOpenCloseDiscard(ATPortableTestContext& context);
bool ATTestAltirraBrowserDenyCooldown(ATPortableTestContext& context);
bool ATTestAltirraBrowserCooldownClockWrap(ATPortableTestContext& context);
bool ATTestAltirraBrowserMultipleLines(ATPortableTestContext& context);
bool ATTestAltirraIDEPhysicalDiskReadOnly(ATPortableTestContext& context);
bool ATTestAltirraIDEPhysicalDiskBounds(ATPortableTestContext& context);
bool ATTestAltirraIDEPhysicalDiskShortRead(ATPortableTestContext& context);
bool ATTestAltirraIDEPhysicalDiskLargeOffset(ATPortableTestContext& context);
bool ATTestAltirraIDEPhysicalDiskLifecycle(ATPortableTestContext& context);
bool ATTestAltirraIDEHardDiskFactoryRaw(ATPortableTestContext& context);
bool ATTestAltirraIDEHardDiskFactoryVHD(ATPortableTestContext& context);
bool ATTestAltirraIDEHardDiskFactoryPhysical(ATPortableTestContext& context);
bool ATTestAltirraIDEVHDImage(ATPortableTestContext& context);
bool ATTestAltirraKernelDB(ATPortableTestContext& context);
bool ATTestAltirraOSTracing(ATPortableTestContext& context);
bool ATTestAltirraOSHelper(ATPortableTestContext& context);
bool ATTestAltirraPNG(ATPortableTestContext& context);
bool ATTestAltirraPNGEncoder(ATPortableTestContext& context);
bool ATTestAltirraPBI(ATPortableTestContext& context);
bool ATTestAltirraPCLinkError(ATPortableTestContext& context);
bool ATTestAltirraPaletteGenerator(ATPortableTestContext& context);
bool ATTestAltirraPaletteSolver(ATPortableTestContext& context);
bool ATTestAltirraSaveStateTypes(ATPortableTestContext& context);
bool ATTestAltirraSaveStateReader(ATPortableTestContext& context);
bool ATTestAltirraSaveStateIO(ATPortableTestContext& context);
bool ATTestAltirraPrinter1020Font(ATPortableTestContext& context);
bool ATTestAltirraPrinter1020(ATPortableTestContext& context);
bool ATTestAltirraPrinterBase(ATPortableTestContext& context);
bool ATTestAltirraPrinterFonts(ATPortableTestContext& context);
bool ATTestAltirraPrinterOutput(ATPortableTestContext& context);
bool ATTestAltirraPrinters(ATPortableTestContext& context);
bool ATTestAltirraPrinterTTFEncoder(ATPortableTestContext& context);
bool ATTestAltirraSAPConverter(ATPortableTestContext& context);
bool ATTestAltirraPokeyTrace(ATPortableTestContext& context);
bool ATTestAltirraPokeySaveCompat(ATPortableTestContext& context);
bool ATTestAltirraTrace(ATPortableTestContext& context);
bool ATTestAltirraTraceCPU(ATPortableTestContext& context);
bool ATTestAltirraTraceVideo(ATPortableTestContext& context);
bool ATTestAltirraTraceFileEncoding(ATPortableTestContext& context);
bool ATTestAltirraTraceFileFormat(ATPortableTestContext& context);
bool ATTestAltirraTraceTape(ATPortableTestContext& context);
bool ATTestAltirraTraceImportAtari800WinPlus(ATPortableTestContext& context);
bool ATTestAltirraTraceImportAtari800Five(ATPortableTestContext& context);
bool ATTestAltirraTraceImportAtari800SkipsInvalidLines(ATPortableTestContext& context);
bool ATTestAltirraCompatEDBTable(ATPortableTestContext& context);
bool ATTestAltirraCompatMarkerEquality(ATPortableTestContext& context);
bool ATTestAltirraCompatEDBSaveLoad(ATPortableTestContext& context);
bool ATTestAltirraCompatEDBCompiledLookup(ATPortableTestContext& context);
bool ATTestAltirraUpdateFeed(ATPortableTestContext& context);
bool ATTestAltirraUIAccessors(ATPortableTestContext& context);
bool ATTestAltirraUIFileFilters(ATPortableTestContext& context);
bool ATTestAltirraSimEventManager(ATPortableTestContext& context);
bool ATTestAltirraStartupLogger(ATPortableTestContext& context);
bool ATTestAltirraTextDOM(ATPortableTestContext& context);
bool ATTestAltirraVideoStillImage(ATPortableTestContext& context);
bool ATTestAltirraVideoManager(ATPortableTestContext& context);
bool ATTestAltirraVersionInfo(ATPortableTestContext& context);
bool ATTestAltirraVBXEState(ATPortableTestContext& context);
bool ATTestAltirraVBXEMemory(ATPortableTestContext& context);
bool ATTestAltirraVBXEBlitter(ATPortableTestContext& context);
bool ATTestAltirraVBXEVideo(ATPortableTestContext& context);
bool ATTestAltirraVBXEDevice(ATPortableTestContext& context);
bool ATTestAltirraGTIARegisters(ATPortableTestContext& context);
bool ATTestAltirraGTIASnapshot(ATPortableTestContext& context);
bool ATTestAltirraGTIAPlayfield(ATPortableTestContext& context);
bool ATTestAltirraANTICRegisters(ATPortableTestContext& context);
bool ATTestAltirraANTICTiming(ATPortableTestContext& context);
bool ATTestAltirraANTICSnapshot(ATPortableTestContext& context);
bool ATTestAltirraANTICKernels(ATPortableTestContext& context);
bool ATTestAltirraPIAInputs(ATPortableTestContext& context);
bool ATTestAltirraProfileBuilder(ATPortableTestContext& context);
bool ATTestAltirraCPUHeatMapMemory(ATPortableTestContext& context);
bool ATTestAltirraCPUHeatMapPropagation(ATPortableTestContext& context);
bool ATTestAltirraCPUHeatMapStack(ATPortableTestContext& context);
bool ATTestAltirraCPUHeatMapTraps(ATPortableTestContext& context);
bool ATTestAltirraCPUHeatMapDiagnostics(ATPortableTestContext& context);
bool ATTestAltirraProfileCounters(ATPortableTestContext& context);
bool ATTestAltirraProfileFrames(ATPortableTestContext& context);
bool ATTestAltirraProfileCallGraph(ATPortableTestContext& context);
bool ATTestAltirraPIARegisters(ATPortableTestContext& context);
bool ATTestAltirraPIAIRQ(ATPortableTestContext& context);
bool ATTestAltirraPIAFloating(ATPortableTestContext& context);
bool ATTestAltirraPIASnapshot(ATPortableTestContext& context);
bool ATTestAltirraPIACountedInputs(ATPortableTestContext& context);
bool ATTestAudioPokeyRegisters(ATPortableTestContext& context);
bool ATTestAudioPokeyTimers(ATPortableTestContext& context);
bool ATTestAudioFilters(ATPortableTestContext& context);
bool ATTestAudioEdgePlayer(ATPortableTestContext& context);
bool ATTestAudioNativeOutput(ATPortableTestContext& context);
bool ATTestAudioNativeBackend(ATPortableTestContext& context);
bool ATTestAudioOutput(ATPortableTestContext& context);
bool ATTestAudioRingBuffer(ATPortableTestContext& context);
bool ATTestCoreChecksum(ATPortableTestContext& context);
bool ATTestCoreFFT(ATPortableTestContext& context);
bool ATTestCoreTimerService(ATPortableTestContext& context);
bool ATTestIOCartridgeImage(ATPortableTestContext& context);
bool ATTestIOCassetteAudioFilters(ATPortableTestContext& context);
bool ATTestIOCassetteDecoder(ATPortableTestContext& context);
bool ATTestIOFLACAccel(ATPortableTestContext& context);
bool ATTestIOVorbis(ATPortableTestContext& context);
bool ATTestKasumiResolve4x(ATPortableTestContext& context);
bool ATTestKasumiResampleStages(ATPortableTestContext& context);
bool ATTestKasumiYCbCr709(ATPortableTestContext& context);
bool ATTestKasumiYUVReference(ATPortableTestContext& context);
bool ATTestNetNativeAddress(ATPortableTestContext& context);
bool ATTestNetLookupWorker(ATPortableTestContext& context);
bool ATTestNetNativeSockets(ATPortableTestContext& context);
bool ATTestNetNativeSocketsQueuedAccept(ATPortableTestContext& context);
bool ATTestNetSocketWorker(ATPortableTestContext& context);
bool ATTestNetVxlanTunnel(ATPortableTestContext& context);
bool ATTestTessaConfig(ATPortableTestContext& context);
bool ATTestTessaContext(ATPortableTestContext& context);
bool ATTestTessaFormat(ATPortableTestContext& context);
bool ATTestTessaProgram(ATPortableTestContext& context);
bool ATTestVDDisplayBicubic(ATPortableTestContext& context);
bool ATTestVDDisplayBloom(ATPortableTestContext& context);
bool ATTestVDDisplayCustomEffect(ATPortableTestContext& context);
bool ATTestVDDisplayDisplayTypes(ATPortableTestContext& context);
bool ATTestVDDisplayFontBitmap(ATPortableTestContext& context);
bool ATTestVDDisplayFrameQueue(ATPortableTestContext& context);
bool ATTestVDDisplayPresentationBuffer(ATPortableTestContext& context);
bool ATTestVDDisplayLogging(ATPortableTestContext& context);
bool ATTestVDDisplayRenderCache(ATPortableTestContext& context);
bool ATTestVDDisplayRenderer(ATPortableTestContext& context);
bool ATTestVDDisplayRendererSoft(ATPortableTestContext& context);
bool ATTestVDDisplayScreenFX(ATPortableTestContext& context);
bool ATTestVDDisplaySoftwareComposition(ATPortableTestContext& context);
bool ATTestVDDisplayTextRenderer(ATPortableTestContext& context);
#if defined(__APPLE__)
bool ATTestVDDisplayViewMac(ATPortableTestContext& context);
bool ATTestVDDisplayAdapterMac(ATPortableTestContext& context);
bool ATTestVDDisplayCompositionMac(ATPortableTestContext& context);
bool ATTestVDDisplayNativeViewMac(ATPortableTestContext& context);
bool ATTestAltirraVideo1090Mac(ATPortableTestContext& context);
bool ATTestAltirraVideoBit3Mac(ATPortableTestContext& context);
bool ATTestAltirraMidiOutputMacRender(ATPortableTestContext& context);
bool ATTestAltirraBrowserMacPresentation(ATPortableTestContext& context);
bool ATTestAltirraUICommandsMacMachineState(ATPortableTestContext& context);
bool ATTestAltirraUICommandFilesMacOpenAndBoot(ATPortableTestContext& context);
bool ATTestAltirraUICommandFilesMacStateRoundTrip(ATPortableTestContext& context);
bool ATTestAltirraUICommandFilesMacRejectNonState(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceMacAttach(ATPortableTestContext& context);
bool ATTestAltirraPipeSerialMacLifecycleAndSettings(ATPortableTestContext& context);
bool ATTestAltirraGenericConfigMacCommit(ATPortableTestContext& context);
bool ATTestAltirraGenericConfigMacCancelIsTransactional(ATPortableTestContext& context);
bool ATTestAltirraGenericConfigMacDefaultRemoval(ATPortableTestContext& context);
bool ATTestAltirraGenericConfigMacValidationStaysOpen(ATPortableTestContext& context);
bool ATTestAltirraGenericConfigMacControllerInitialValues(ATPortableTestContext& context);
bool ATTestAltirraNetSerialConfigMacValidationAndCommit(ATPortableTestContext& context);
bool ATTestAltirraNetSerialConfigMacCancelTransactional(ATPortableTestContext& context);
bool ATTestAltirraAdapterConfigMac850SoundBoard(ATPortableTestContext& context);
bool ATTestAltirraNetSerialConfigMacSIOBridgeLoopback(ATPortableTestContext& context);
bool ATTestAltirraComputerEyesMacSliderCommitAndCancel(ATPortableTestContext& context);
bool ATTestAltirraParFileWriterMacRequiredPathAndOutput(ATPortableTestContext& context);
bool ATTestAltirraCorvusMacOptionsAndSettings(ATPortableTestContext& context);
bool ATTestAltirraXEP80MacPortMappingAndSettings(ATPortableTestContext& context);
bool ATTestAltirra815MacDriveAndInvertOptions(ATPortableTestContext& context);
bool ATTestAltirraSIDE3MacDefaultsAndOptions(ATPortableTestContext& context);
bool ATTestAltirraVBXEMacOptionsAndSettings(ATPortableTestContext& context);
bool ATTestAltirraKMKJZIDEMacOptionsAndSettings(ATPortableTestContext& context);
bool ATTestAltirraCovoxMacRangesChannelsAndFallback(ATPortableTestContext& context);
bool ATTestAltirraKMKJZIDE2MacOptionsAndSettings(ATPortableTestContext& context);
bool ATTestAltirraATR8000MacDrivesAndSignals(ATPortableTestContext& context);
bool ATTestAltirraPercomRFDMacOptionsAndSettings(ATPortableTestContext& context);
bool ATTestAltirraPercomATMacOptionsAndSettings(ATPortableTestContext& context);
bool ATTestAltirraPercomATSPDMacOptionsAndSettings(ATPortableTestContext& context);
bool ATTestAltirraAMDCMacSwitchesAndSettings(ATPortableTestContext& context);
bool ATTestAltirraVirtFATMacRequiredPathAndDevices(ATPortableTestContext& context);
bool ATTestAltirraGenericDirectoryPickerMac(ATPortableTestContext& context);
bool ATTestAltirraHappy810MacRateAndSettings(ATPortableTestContext& context);
bool ATTestAltirraHappy810MacInactiveRateAndCancel(ATPortableTestContext& context);
bool ATTestAltirraDongleMacMappingAndSettings(ATPortableTestContext& context);
bool ATTestAltirraDongleMacValidationAndCancel(ATPortableTestContext& context);
bool ATTestAltirraVeronicaMacVersionAndSettings(ATPortableTestContext& context);
bool ATTestAltirraBlackBoxMacOptionsAndSettings(ATPortableTestContext& context);
bool ATTestAltirraStringDropDownMacTermsAndCustomValues(ATPortableTestContext& context);
bool ATTestAltirraStringDropDownMacEditableAndTransactional(ATPortableTestContext& context);
bool ATTestAltirraModemMacCommonSettingsAndDependencies(ATPortableTestContext& context);
bool ATTestAltirraModemMacListenerValidationAndCancel(ATPortableTestContext& context);
bool ATTestAltirraModemMacModelControlsAndSettings(ATPortableTestContext& context);
bool ATTestAltirraSX212MacRatesAndCancellation(ATPortableTestContext& context);
bool ATTestAltirraMyIDE2MacVersionAndSettings(ATPortableTestContext& context);
bool ATTestAltirraDiskDriveFullMacIdsAndDevices(ATPortableTestContext& context);
bool ATTestAltirraQuickStateMacEmptyLoadAndArguments(ATPortableTestContext& context);
bool ATTestAltirraQuickStateMacRAMCPUAndExecution(ATPortableTestContext& context);
bool ATTestAltirraQuickStateMacReplaceAndRepeatLoad(ATPortableTestContext& context);
bool ATTestAltirraQuickStateMacLifecycleAndAppIsolation(ATPortableTestContext& context);
bool ATTestAltirraQuickStateMacPartialSaveCancellation(ATPortableTestContext& context);
bool ATTestAltirraMouseInputMacPresetsAndLifecycle(ATPortableTestContext& context);
bool ATTestAltirraMouseInputMacWindowBeamAndMapChange(ATPortableTestContext& context);
bool ATTestNativeUIMouseCaptureMac(ATPortableTestContext& context);
bool ATTestAltirraJoystickMacXboxConsoleControls(ATPortableTestContext& context);
bool ATTestAltirraJoystickMacMultiplePorts(ATPortableTestContext& context);
bool ATTestAltirraJoystickSetupPreviewCancel(ATPortableTestContext& context);
bool ATTestAltirraJoystickSetupAcceptDefaultsAndRange(ATPortableTestContext& context);
bool ATTestAltirraJoystickSetupChooserAndLifecycle(ATPortableTestContext& context);
bool ATTestAltirraJoystickMacPresetsAndButtonRoute(ATPortableTestContext& context);
bool ATTestAltirraJoystickMacPausedPollAndRescan(ATPortableTestContext& context);
bool ATTestAltirraJoystickMacApplicationIsolation(ATPortableTestContext& context);
bool ATTestAltirraJoystickMacNativeSourceLifecycle(ATPortableTestContext& context);
bool ATTestAltirraJoystickMacAxisMapping(ATPortableTestContext& context);
bool ATTestAltirraJoystickMacHatSwitch(ATPortableTestContext& context);
bool ATTestAltirraJoystickMacStableIdentityAndPairing(ATPortableTestContext& context);
bool ATTestAltirraDevicesMacWindowAndBusMutation(ATPortableTestContext& context);
bool ATTestAltirraDevicesMacConfigurationFiles(ATPortableTestContext& context);
bool ATTestAltirraDevicesMacDetachCancelsRefresh(ATPortableTestContext& context);
bool ATTestAltirraDevicesApplicationMacCatalogAndLifecycle(ATPortableTestContext& context);
bool ATTestAltirraPipeSerialMacOccupiedEndpointRollback(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceMacUICommand(ATPortableTestContext& context);
bool ATTestAltirraCustomDeviceMacCancelAfterClose(ATPortableTestContext& context);
bool ATTestAltirraUICommandsMacPauseResetAndArguments(ATPortableTestContext& context);
bool ATTestAltirraBrowserMacDeny(ATPortableTestContext& context);
bool ATTestAltirraBrowserMacApplicationToggle(ATPortableTestContext& context);
bool ATTestAltirraBrowserMacApplicationRequest(ATPortableTestContext& context);
bool ATTestAltirraMidiOutputMacReset(ATPortableTestContext& context);
bool ATTestAltirraGTIADisplayMac(ATPortableTestContext& context);
bool ATTestAltirraGTIAFrameMac(ATPortableTestContext& context);
bool ATTestAltirraANTICFrameMac(ATPortableTestContext& context);
bool ATTestAltirraConsoleMac(ATPortableTestContext& context);
bool ATTestAltirraUIRenderMacControls(ATPortableTestContext& context);
bool ATTestAltirraUIRenderMacLayout(ATPortableTestContext& context);
bool ATTestAltirraUIRenderMacCloseDuringUpdate(ATPortableTestContext& context);
bool ATTestAltirraEnhancedTextMacHardwarePresentation(ATPortableTestContext& context);
bool ATTestAltirraEnhancedTextMacSoftwareCIO(ATPortableTestContext& context);
bool ATTestAltirraEnhancedTextMacModeTransitions(ATPortableTestContext& context);
bool ATTestAltirraEnhancedTextMacSoftwareRoutingAndPaste(ATPortableTestContext& context);
bool ATTestAltirraEnhancedTextMacNativeInputEvents(ATPortableTestContext& context);
bool ATTestAltirraEnhancedTextMacResizeAndLifecycle(ATPortableTestContext& context);
bool ATTestAltirraSpeedMacRateBudgetAndAudio(ATPortableTestContext& context);
bool ATTestAltirraSpeedMacFrameModesAndVideoStandards(ATPortableTestContext& context);
bool ATTestAltirraSpeedMacWarpSourcesAndSlowMotion(ATPortableTestContext& context);
bool ATTestAltirraSpeedMacPersistenceAndRecreateDefaults(ATPortableTestContext& context);
bool ATTestAltirraSpeedMacValidationAndNoReset(ATPortableTestContext& context);
bool ATTestAltirraSpeedMacInvalidPreferencesUseDefaults(ATPortableTestContext& context);
bool ATTestAltirraCaptionMacDefaultAndLiveMachineState(ATPortableTestContext& context);
bool ATTestAltirraCaptionMacCustomUnicodeAndDebuggerState(ATPortableTestContext& context);
bool ATTestAltirraCaptionMacFPSAndLiveFrameCounter(ATPortableTestContext& context);
bool ATTestAltirraCaptionMacInvalidTemplateRollsBack(ATPortableTestContext& context);
bool ATTestAltirraCaptionMacPreferencePersistenceAndFallback(ATPortableTestContext& context);
bool ATTestAltirraCaptionMacDestroyDuringTitleChange(ATPortableTestContext& context);
bool ATTestAltirraCaptionSettingsMacTemplateValidation(ATPortableTestContext& context);
bool ATTestAltirraCaptionSettingsMacDialogValidationAndUnicode(ATPortableTestContext& context);
bool ATTestAltirraCaptionSettingsMacDialogRestoreAndCancel(ATPortableTestContext& context);
bool ATTestAltirraApplicationActivityMacInactiveFreezeAndResume(ATPortableTestContext& context);
bool ATTestAltirraApplicationActivityMacDisabledContinuesAndChildWindow(ATPortableTestContext& context);
bool ATTestAltirraApplicationActivityMacManualPauseAndDebuggerStop(ATPortableTestContext& context);
bool ATTestAltirraApplicationActivityMacToggleWhileInactive(ATPortableTestContext& context);
bool ATTestAltirraApplicationActivityMacPersistenceAndEmbeddingOptOut(ATPortableTestContext& context);
bool ATTestAltirraApplicationActivityMacDestroyDetachesNotifications(ATPortableTestContext& context);
bool ATTestAltirraPowerOnDelayMacCommandsAndNoReset(ATPortableTestContext& context);
bool ATTestAltirraPowerOnDelayMacAppliesOnNextColdReset(ATPortableTestContext& context);
bool ATTestAltirraPowerOnDelayMacPALAndNTSCThresholds(ATPortableTestContext& context);
bool ATTestAltirraPowerOnDelayMacPreferenceStartupAndRecreate(ATPortableTestContext& context);
bool ATTestAltirraPowerOnDelayMacEmbeddingIgnoresPreferences(ATPortableTestContext& context);
bool ATTestAltirraPowerOnDelayMacMalformedPreferencesFallback(ATPortableTestContext& context);
bool ATTestAltirraApplicationMenuMacCanonicalHierarchyAndOrder(ATPortableTestContext& context);
bool ATTestAltirraApplicationMenuMacCommandIdentityAndDisabledFallback(ATPortableTestContext& context);
bool ATTestAltirraApplicationMenuMacResolvedActionDispatch(ATPortableTestContext& context);
bool ATTestAltirraApplicationMenuMacDynamicAnchorsAndMnemonics(ATPortableTestContext& context);
bool ATTestAltirraApplicationMenuMacAutoreleaseAndRebuildOwnership(ATPortableTestContext& context);
bool ATTestAltirraApplicationMenuMacRejectsInvalidDepth(ATPortableTestContext& context);
bool ATTestAltirraSystemSettingsMacWindowLifecycle(ATPortableTestContext& context);
bool ATTestAltirraSystemSettingsMacLeafDispatchAndSubmenuOwnership(ATPortableTestContext& context);
bool ATTestAltirraSystemSettingsMacRebuildShowsLateMenuItems(ATPortableTestContext& context);
bool ATTestAltirraSystemSettingsMacParentCloseDetaches(ATPortableTestContext& context);
bool ATTestAltirraSystemSettingsMacReentrantDetachDuringDispatch(ATPortableTestContext& context);
bool ATTestAltirraBootStorageMacMaskAndSelectedTargets(ATPortableTestContext& context);
bool ATTestAltirraBootStorageMacOpenImagePreservesUnselected(ATPortableTestContext& context);
bool ATTestAltirraBootStorageMacCommandsAndArguments(ATPortableTestContext& context);
bool ATTestAltirraBootStorageMacInvalidAndIncompatiblePreserveState(ATPortableTestContext& context);
bool ATTestAltirraBootStorageMacDirtyHeadlessCancelAndAlertChoices(ATPortableTestContext& context);
bool ATTestAltirraBootStorageMacOpenReplacementDirtySlot(ATPortableTestContext& context);
bool ATTestAltirraBootStorageMacSnapshotAndProgramUnload(ATPortableTestContext& context);
bool ATTestAltirraBootStorageMacPreferencesAndEmbedding(ATPortableTestContext& context);
bool ATTestAltirraBootStorageMacReentrantBusyAndDestroy(ATPortableTestContext& context);
bool ATTestAltirraResetPolicyMacDefaultFlagsAndCommands(ATPortableTestContext& context);
bool ATTestAltirraResetPolicyMacBasicAndVideoOff(ATPortableTestContext& context);
bool ATTestAltirraResetPolicyMacBasicZeroTickAndAdvancedPrompt(ATPortableTestContext& context);
bool ATTestAltirraResetPolicyMacVideoZeroTickAndAdvancedPrompt(ATPortableTestContext& context);
bool ATTestAltirraResetPolicyMacVideo5200AndSameValue(ATPortableTestContext& context);
bool ATTestAltirraResetPolicyMacCartridgeAttachDetachAndSecondary(ATPortableTestContext& context);
bool ATTestAltirraResetPolicyMacAdvancedCartridgePromptAndPausedState(ATPortableTestContext& context);
bool ATTestAltirraResetPolicyMacCartridgeOffAndForcedMode(ATPortableTestContext& context);
bool ATTestAltirraResetPolicyMacDirtyCartridgeCancelAndAccept(ATPortableTestContext& context);
bool ATTestAltirraResetPolicyMacGenericOpenAndForceAPI(ATPortableTestContext& context);
bool ATTestAltirraResetPolicyMacPreferencesAndDestroyDuringAlert(ATPortableTestContext& context);
bool ATTestAltirraBootSettingsMacDialogControlsAndSeeds(ATPortableTestContext& context);
bool ATTestAltirraBootSettingsMacDisabledAndDestroyedDialog(ATPortableTestContext& context);
bool ATTestAltirraBootOptionsMacCommandsAndSeed(ATPortableTestContext& context);
bool ATTestAltirraBootOptionsMacPreferenceValidationAndRecreate(ATPortableTestContext& context);
bool ATTestAltirraDisplayOptionsMacCommandsAndNoMachineMutation(ATPortableTestContext& context);
bool ATTestAltirraDisplayOptionsMacValidationPersistenceAndEmbedding(ATPortableTestContext& context);
bool ATTestAltirraDisplayOptionsMacDestinationMapping(ATPortableTestContext& context);
bool ATTestAltirraPanZoomMacToolActivationEscapeAndNoReset(ATPortableTestContext& context);
bool ATTestAltirraPanZoomMacGesturesAndBackgroundFallback(ATPortableTestContext& context);
bool ATTestAltirraPanZoomMacCancellationAndRecreate(ATPortableTestContext& context);
bool ATTestAltirraLightPenCalibrationMacCommandRestartEscapeAndExclusivity(ATPortableTestContext& context);
bool ATTestAltirraLightPenCalibrationMacBothCorrectionPhases(ATPortableTestContext& context);
bool ATTestAltirraLightPenCalibrationMacEscapeAndInstanceIsolation(ATPortableTestContext& context);
bool ATTestAltirraLightPenCalibrationMacDestroyDuringNotification(ATPortableTestContext& context);
bool ATTestAltirraLightPenCalibrationInputMac(ATPortableTestContext& context);
bool ATTestAltirraLightPenOptionsMacDefaultsSetterInvalidAtomicAndNoReset(ATPortableTestContext& context);
bool ATTestAltirraLightPenOptionsMacDialogCommandAndArguments(ATPortableTestContext& context);
bool ATTestAltirraLightPenOptionsMacPersistenceEmbeddingAndMalformedRead(ATPortableTestContext& context);
bool ATTestAltirraLightPenOptionsMacCalibrationPersistsCorrection(ATPortableTestContext& context);
bool ATTestAltirraLightPenSettingsMacStagingCancelAndSteppers(ATPortableTestContext& context);
bool ATTestAltirraLightPenSettingsMacValidationAndApply(ATPortableTestContext& context);
bool ATTestAltirraLightPenSettingsMacDestroyAndParentClose(ATPortableTestContext& context);
bool ATTestAltirraFullscreenMacHiddenDeferredLifetimeToolsAndNoReset(ATPortableTestContext& context);
bool ATTestAltirraFullscreenMacProfilePersistenceMalformedAndEmbedding(ATPortableTestContext& context);
bool ATTestAltirraFullscreenMacCommandArgumentsAndNoReset(ATPortableTestContext& context);
bool ATTestAltirraFullscreenMacAppKitSpacesTransitionsAndRapidRequests(ATPortableTestContext& context);
bool ATTestAltirraFullscreenControllerMacDeferredAndCoalesced(ATPortableTestContext& context);
bool ATTestAltirraFullscreenControllerMacFailureBridge(ATPortableTestContext& context);
bool ATTestAltirraFullscreenControllerMacDetachReattachAndCallbackLifetime(ATPortableTestContext& context);
bool ATTestAltirraKeyboardApplicationMacNativeDispatchAndRelease(ATPortableTestContext& context);
bool ATTestAltirraKeyboardApplicationMacPhysicalBASIC(ATPortableTestContext& context);
bool ATTestAltirraKeyboardInputMacNativeNaturalRawRelease(ATPortableTestContext& context);
bool ATTestAltirraKeyboardInputMacDirectCookedAndCustomMappings(ATPortableTestContext& context);
bool ATTestAltirraKeyboardInputMacFunctionConsoleAndBreakRelease(ATPortableTestContext& context);
bool ATTestAltirraKeyboardInputMac1200XLFunctionArrowAndKeypadTranslation(ATPortableTestContext& context);
bool ATTestAltirraKeyboardInputMacMappedModifierOverlap(ATPortableTestContext& context);
bool ATTestAltirraKeyboardInputMacProgrammaticIMEAndLifecycle(ATPortableTestContext& context);
bool ATTestAltirraKeyboardOptionsMacCommandsValidationAndNoReset(ATPortableTestContext& context);
bool ATTestAltirraKeyboardOptionsMacMapCopyValidationAndIsolation(ATPortableTestContext& context);
bool ATTestAltirraKeyboardOptionsMacProfileRoundTripMalformedAndEmbedding(ATPortableTestContext& context);
bool ATTestAltirraKeyboardOptionsMacColdResetShiftPolicy(ATPortableTestContext& context);
bool ATTestAltirraKeyboardSettingsMacGeneratedConfigureControls(ATPortableTestContext& context);
bool ATTestAltirraKeyboardSettingsMacCustomLayoutControlsDisabled(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeMacParentCloseCancelsLiveSheet(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeMacSelectionAndFileIO(ATPortableTestContext& context);
bool ATTestAltirraKeyboardInputMacPhysicalTranslationBoundaries(ATPortableTestContext& context);
bool ATTestAltirraKeyboardInputMacCapsLockPulsesAcrossScanModes(ATPortableTestContext& context);
bool ATTestAltirraKeyboardInputMacCapsLockCustomMapPriorityAndLifetime(ATPortableTestContext& context);
bool ATTestAltirraKeyboardApplicationMacCapsLockPulsesAndCommandGate(ATPortableTestContext& context);
bool ATTestAltirraKeyboardApplicationMacEditorCommandPolicyAndNoReset(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsMacDefaultActionsAndPulsePair(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsMacContextAndExtendedKeys(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsMacReleaseAfterModifierAndContextChange(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsMacDownOnlyAndUpOnly(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsMacReleaseAllAndTableReplacement(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsMacDetachAndReentrantRelease(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsMacDriverInputMapPriorityAndTextBypass(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsApplicationMacDefaultDispatchAndModifierRelease(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsApplicationMacRemappingNoGuestLeakOrReset(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsApplicationMacFocusModeAndDestroyCleanup(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsApplicationMacLegacySettingsAndPersistenceGate(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsApplicationMacHostDispatchCanCloseApplication(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeMacCloseEditorWithPendingAlertAndReopen(ATPortableTestContext& context);
bool ATTestDitaAccelMacPhysicalKeyBoundaries(ATPortableTestContext& context);
bool ATTestDitaAccelMacExtendedAndKeypadKeys(ATPortableTestContext& context);
bool ATTestDitaAccelMacFunctionKeyRange(ATPortableTestContext& context);
bool ATTestDitaAccelMacFormatting(ATPortableTestContext& context);
bool ATTestDitaAccelMacCharacterMappingUsesCurrentLayout(ATPortableTestContext& context);
bool ATTestDitaAccelMacCharacterConversionsAreAtomic(ATPortableTestContext& context);
bool ATTestDitaAccelMacAlreadyCookedIsPreserved(ATPortableTestContext& context);
bool ATTestNativeUIAccelEditMacCancelIsAtomic(ATPortableTestContext& context);
bool ATTestNativeUIAccelEditMacBindingSelectionAndUnboundPreselect(ATPortableTestContext& context);
bool ATTestNativeUIAccelEditMacPhysicalCaptureAndNextTab(ATPortableTestContext& context);
bool ATTestNativeUIAccelEditMacFilterAndRemove(ATPortableTestContext& context);
bool ATTestNativeUIAccelEditMacConflictReassignAndResetSheet(ATPortableTestContext& context);
bool ATTestNativeUIAccelEditMacCookedIMEAndInvalidText(ATPortableTestContext& context);
bool ATTestNativeUIAccelEditMacPreselectAndParentClosure(ATPortableTestContext& context);
bool ATTestAltirraProgressApplicationMacRealCASAndRestoration(ATPortableTestContext& context);
bool ATTestAltirraProgressApplicationMacCancellationIsTransactionalAndReopens(ATPortableTestContext& context);
bool ATTestAltirraProgressApplicationMacParentCloseDefersDestruction(ATPortableTestContext& context);
bool ATTestAltirraProgressApplicationMacPreservesHostHandlerAndErrors(ATPortableTestContext& context);
bool ATTestAltirraProgressApplicationMacHiddenAndPanelDisabledEmbedding(ATPortableTestContext& context);
bool ATTestAltirraUIProgressMacSynchronousNestedClampAndStatus(ATPortableTestContext& context);
bool ATTestAltirraUIProgressMacCancelAndParentClose(ATPortableTestContext& context);
bool ATTestAltirraUIProgressMacWorkerSuccessAndIndeterminate(ATPortableTestContext& context);
bool ATTestAltirraUIProgressMacWorkerCancellationAndVisibleError(ATPortableTestContext& context);
bool ATTestAltirraUIProgressMacParentCloseAndReopen(ATPortableTestContext& context);
bool ATTestAltirraUIProgressMacResetKeepsExplicitParent(ATPortableTestContext& context);
bool ATTestAltirraUIProgressMacSynchronousUpdatePumpsDueTimer(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsEditorMacAvailabilityArgumentsAndNoReset(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsEditorMacCommandCancelIsAtomic(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsEditorMacApplyAndPhysicalDispatchNoReset(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsEditorMacPersistenceAndEmbedding(ATPortableTestContext& context);
bool ATTestAltirraKeyboardShortcutsEditorMacParentCloseCancelsStagedChanges(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeMacAvailabilityAndCancelAtomic(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeMacVirtualCaptureAndAcceptNoReset(ATPortableTestContext& context);
bool ATTestAltirraKeyboardCustomizeMacCharacterCaptureAndCodecAtomicity(ATPortableTestContext& context);
bool ATTestNativeUIMagnifyMac(ATPortableTestContext& context);
bool ATTestVDDisplayFilteringMac(ATPortableTestContext& context);
bool ATTestAltirraApplicationMacBootAndInput(ATPortableTestContext& context);
bool ATTestAltirraApplicationMacControls(ATPortableTestContext& context);
bool ATTestAltirraApplicationMacFiles(ATPortableTestContext& context);
bool ATTestAltirraApplicationMacCloseDuringAdvance(ATPortableTestContext& context);
bool ATTestAltirraApplicationMacTimer(ATPortableTestContext& context);
bool ATTestAltirraApplicationMacSocketLifetime(ATPortableTestContext& context);
bool ATTestAltirraFirmwareMenuMacChoicesAndRefresh(ATPortableTestContext& context);
bool ATTestAltirraFirmwareMenuMacSelectionAndReset(ATPortableTestContext& context);
bool ATTestAltirraFirmwareMenuMacPreferencesAndValidation(ATPortableTestContext& context);
bool ATTestAltirraFirmwareMenuMacHardwareSwitchAndCancel(ATPortableTestContext& context);
bool ATTestAltirraFirmwareMenuMacLifecycle(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogMacRowsAndFilters(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogMacImportAndEditor(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogMacManualCancelAndValidation(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogMacBlankConfirmation(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogMacHostInvalidationDuringEditor(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogMacRenameDefaultsAndSpecific(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogMacClearAndBuiltins(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogMacScanAndDetach(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogMacAuditAndLifecycle(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogApplicationLifecycle(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogActiveRemovalAndReset(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogRetagRepairAndTypedDefault(ATPortableTestContext& context);
bool ATTestAltirraFirmwareCatalogRenameKeepsMachineState(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacBindingAndCommands(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacAssemblerAndHistory(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacBreakpointAndStep(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacMemoryAndWatch(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacSourceAbsolute(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacSourceRelative(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacHiddenBreakpoint(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacHideAndReopen(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacTwoMachines(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacDestroyDuringOutput(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacDestroyDuringRefresh(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacReleaseDuringOutput(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacStepOverOut(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacHiddenTranscript(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacMemoryWrap(ATPortableTestContext& context);
bool ATTestAltirraDebuggerMacSparseTargets(ATPortableTestContext& context);
bool ATTestAltirraUIStatusMacControls(ATPortableTestContext& context);
bool ATTestAltirraUIAudioMacControls(ATPortableTestContext& context);
bool ATTestAltirraSimulatorMacBootFrame(ATPortableTestContext& context);
bool ATTestAltirraUIAudioMacStereoCapture(ATPortableTestContext& context);
bool ATTestAltirraUIAudioMacRateButtons(ATPortableTestContext& context);
bool ATTestAltirraUIAudioMacLifecycle(ATPortableTestContext& context);
bool ATTestAltirraUIAudioMacSID(ATPortableTestContext& context);
bool ATTestAltirraUIAudioMacChild(ATPortableTestContext& context);
bool ATTestAltirraUIAudioMacCloseDuringUpdate(ATPortableTestContext& context);
bool ATTestAltirraUIStatusMacTimer(ATPortableTestContext& context);
bool ATTestAltirraUIStatusMacSegments(ATPortableTestContext& context);
bool ATTestAltirraUIStatusMacChild(ATPortableTestContext& context);
bool ATTestAltirraUIStatusMacCloseDuringUpdate(ATPortableTestContext& context);
bool ATTestAltirraUIStatusMacReleaseDuringClock(ATPortableTestContext& context);
bool ATTestAltirraDebuggerLogMac(ATPortableTestContext& context);
bool ATTestNativeUIWindowProxyMac(ATPortableTestContext& context);
bool ATTestNativeUIWindowEventsMac(ATPortableTestContext& context);
#endif
bool ATTestNativeUIWindowProxy(ATPortableTestContext& context);
bool ATTestNativeUIWindowLifecycle(ATPortableTestContext& context);
bool ATTestSystemBinary(ATPortableTestContext& context);
bool ATTestSystemBitMath(ATPortableTestContext& context);
bool ATTestSystemCache(ATPortableTestContext& context);
bool ATTestSystemCommandLine(ATPortableTestContext& context);
bool ATTestSystemConstexpr(ATPortableTestContext& context);
bool ATTestSystemCPUAccel(ATPortableTestContext& context);
bool ATTestSystemDate(ATPortableTestContext& context);
bool ATTestSystemDebug(ATPortableTestContext& context);
bool ATTestSystemError(ATPortableTestContext& context);
bool ATTestSystemEvent(ATPortableTestContext& context);
bool ATTestSystemFile(ATPortableTestContext& context);
bool ATTestSystemFileAsync(ATPortableTestContext& context);
bool ATTestSystemFileStream(ATPortableTestContext& context);
bool ATTestSystemFileWatcher(ATPortableTestContext& context);
bool ATTestSystemFileSys(ATPortableTestContext& context);
bool ATTestSystemFraction(ATPortableTestContext& context);
bool ATTestSystemHash(ATPortableTestContext& context);
bool ATTestSystemHalfFloat(ATPortableTestContext& context);
bool ATTestSystemInt128(ATPortableTestContext& context);
bool ATTestSystemLinearAlloc(ATPortableTestContext& context);
bool ATTestSystemMath(ATPortableTestContext& context);
bool ATTestSystemMemory(ATPortableTestContext& context);
bool ATTestSystemProcess(ATPortableTestContext& context);
bool ATTestSystemRegistry(ATPortableTestContext& context);
bool ATTestSystemRegistryMemory(ATPortableTestContext& context);
bool ATTestSystemRefCount(ATPortableTestContext& context);
bool ATTestSystemStrUtil(ATPortableTestContext& context);
bool ATTestSystemText(ATPortableTestContext& context);
bool ATTestSystemThread(ATPortableTestContext& context);
bool ATTestSystemThunk(ATPortableTestContext& context);
bool ATTestSystemTime(ATPortableTestContext& context);
bool ATTestSystemTLS(ATPortableTestContext& context);
bool ATTestSystemVDAlloc(ATPortableTestContext& context);
bool ATTestSystemVDFunction(ATPortableTestContext& context);
bool ATTestSystemVDString(ATPortableTestContext& context);
bool ATTestSystemVDSTL(ATPortableTestContext& context);
bool ATTestSystemVDSTLHash(ATPortableTestContext& context);
bool ATTestSystemVDSTLHashTable(ATPortableTestContext& context);
bool ATTestSystemVectors(ATPortableTestContext& context);
bool ATTestSystemZip(ATPortableTestContext& context);

const ATPortableTestCase *ATGetPortableTests(size_t& count) {
	static const ATPortableTestCase kTests[] = {
		{ "Altirra_ArtifactingFilters", ATTestAltirraArtifactingFilters },
		{ "Altirra_ArtifactingParams", ATTestAltirraArtifactingParams },
		{ "Altirra_ArtifactingEngine", ATTestAltirraArtifactingEngine },
		{ "Altirra_ConsoleText", ATTestAltirraConsoleText },
		{ "Altirra_ArtifactingColorCorrect", ATTestAltirraArtifactingColorCorrect },
		{ "Altirra_ArtifactingNEON", ATTestAltirraArtifactingNEON },
		{ "Altirra_ArtifactingNTSCNEON", ATTestAltirraArtifactingNTSCNEON },
		{ "Altirra_ArtifactingPALNEON", ATTestAltirraArtifactingPALNEON },
		{ "Altirra_ArtifactingPALScalar", ATTestAltirraArtifactingPALScalar },
		{ "Altirra_AudioRawSource", ATTestAltirraAudioRawSource },
		{ "Altirra_AudioStockSamples", ATTestAltirraAudioStockSamples },
		{ "Altirra_BlockDevDiskAdapter", ATTestAltirraBlockDevDiskAdapter },
		{ "Altirra_Callback", ATTestAltirraCallback },
		{ "Altirra_CartridgePort", ATTestAltirraCartridgePort },
		{ "Altirra_CIORegistration", ATTestAltirraCIORegistration },
		{ "Altirra_CIOFullTable", ATTestAltirraCIOFullTable },
		{ "Altirra_CIOMemory", ATTestAltirraCIOMemory },
		{ "Altirra_CIOCommands", ATTestAltirraCIOCommands },
		{ "Altirra_CIOAsync", ATTestAltirraCIOAsync },
		{ "Altirra_CIOLifecycle", ATTestAltirraCIOLifecycle },
		{ "Altirra_CIOBytes", ATTestAltirraCIOBytes },
		{ "Altirra_CIOBurst", ATTestAltirraCIOBurst },
		{ "Altirra_CIOWriteAccel", ATTestAltirraCIOWriteAccel },
		{ "Altirra_CIOWriteGuards", ATTestAltirraCIOWriteGuards },
		{ "Altirra_CIOCPU", ATTestAltirraCIOCPU },
		{ "Altirra_CIOPBI", ATTestAltirraCIOPBI },
		{ "Altirra_CIOROM", ATTestAltirraCIOROM },
		{ "Altirra_CIOPrinter", ATTestAltirraCIOPrinter },
		{ "Altirra_CIOEditor", ATTestAltirraCIOEditor },
		{ "Altirra_CIOCassette", ATTestAltirraCIOCassette },
		{ "Altirra_VirtualScreenOutput", ATTestAltirraVirtualScreenOutput },
		{ "Altirra_VirtualScreenControls", ATTestAltirraVirtualScreenControls },
		{ "Altirra_VirtualScreenEditing", ATTestAltirraVirtualScreenEditing },
		{ "Altirra_VirtualScreenScroll", ATTestAltirraVirtualScreenScroll },
		{ "Altirra_VirtualScreenResize", ATTestAltirraVirtualScreenResize },
		{ "Altirra_VirtualScreenInput", ATTestAltirraVirtualScreenInput },
		{ "Altirra_VirtualScreenKeyboard", ATTestAltirraVirtualScreenKeyboard },
		{ "Altirra_VirtualScreenModes", ATTestAltirraVirtualScreenModes },
		{ "Altirra_VirtualScreenReset", ATTestAltirraVirtualScreenReset },
		{ "Altirra_VirtualScreenCPU", ATTestAltirraVirtualScreenCPU },
		{ "Altirra_VirtualScreenLineInputMode", ATTestAltirraVirtualScreenLineInputMode },
		{ "Altirra_BasicLoaderCommand", ATTestAltirraBasicLoaderCommand },
		{ "Altirra_BasicLoaderIO", ATTestAltirraBasicLoaderIO },
		{ "Altirra_BasicLoaderTape", ATTestAltirraBasicLoaderTape },
		{ "Altirra_BasicLoaderLifecycle", ATTestAltirraBasicLoaderLifecycle },
		{ "Altirra_ProgramLoaderSegments", ATTestAltirraProgramLoaderSegments },
		{ "Altirra_ProgramLoaderCPU", ATTestAltirraProgramLoaderCPU },
		{ "Altirra_ProgramLoaderValidation", ATTestAltirraProgramLoaderValidation },
		{ "Altirra_ProgramLoaderLifecycle", ATTestAltirraProgramLoaderLifecycle },
		{ "Altirra_ProgramLoaderRandomization", ATTestAltirraProgramLoaderRandomization },
		{ "Altirra_ProgramLoaderSymbols", ATTestAltirraProgramLoaderSymbols },
		{ "Altirra_ProgramLoaderDisk", ATTestAltirraProgramLoaderDisk },
		{ "Altirra_ProgramLoaderType3", ATTestAltirraProgramLoaderType3 },
		{ "Altirra_DeviceRegistration", ATTestAltirraDeviceRegistration },
		{ "Altirra_DeviceRollback", ATTestAltirraDeviceRollback },
		{ "Altirra_DeviceCallbacks", ATTestAltirraDeviceCallbacks },
		{ "Altirra_DeviceServices", ATTestAltirraDeviceServices },
		{ "Altirra_DeviceReconfigure", ATTestAltirraDeviceReconfigure },
		{ "Altirra_DeviceSweep", ATTestAltirraDeviceSweep },
		{ "Altirra_DevicePaths", ATTestAltirraDevicePaths },
		{ "Altirra_DeviceJSON", ATTestAltirraDeviceJSON },
		{ "Altirra_DeviceAttachment", ATTestAltirraDeviceAttachment },
		{ "Altirra_DeviceSnapshots", ATTestAltirraDeviceSnapshots },
		{ "Altirra_DeviceNVRAM", ATTestAltirraDeviceNVRAM },
		{ "Altirra_DeviceStorage", ATTestAltirraDeviceStorage },
		{ "Altirra_CPUTraceHistory", ATTestAltirraCPUTraceHistory },
		{ "Altirra_CPUTraceModes", ATTestAltirraCPUTraceModes },
		{ "Altirra_CPUTraceContexts", ATTestAltirraCPUTraceContexts },
		{ "Altirra_CPUTraceIdle", ATTestAltirraCPUTraceIdle },
		{ "Altirra_CPUTraceBASIC", ATTestAltirraCPUTraceBASIC },
		{ "Altirra_CPUTraceLive", ATTestAltirraCPUTraceLive },
		{ "Altirra_CPUTraceOverflow", ATTestAltirraCPUTraceOverflow },
		{ "Altirra_CPUTraceLifecycle", ATTestAltirraCPUTraceLifecycle },
		{ "Altirra_MathPackIntegers", ATTestAltirraMathPackIntegers },
		{ "Altirra_MathPackStrings", ATTestAltirraMathPackStrings },
		{ "Altirra_MathPackArithmetic", ATTestAltirraMathPackArithmetic },
		{ "Altirra_MathPackFunctions", ATTestAltirraMathPackFunctions },
		{ "Altirra_MathPackMemory", ATTestAltirraMathPackMemory },
		{ "Altirra_MathPackHooks", ATTestAltirraMathPackHooks },
		{ "Altirra_FastBootClear", ATTestAltirraFastBootClear },
		{ "Altirra_FastBootMemCheck", ATTestAltirraFastBootMemCheck },
		{ "Altirra_FastBootChecksum", ATTestAltirraFastBootChecksum },
		{ "Altirra_FastBootLifecycle", ATTestAltirraFastBootLifecycle },
		{ "Altirra_CartridgeMapping", ATTestAltirraCartridgeMapping },
		{ "Altirra_CartridgeDataBanking", ATTestAltirraCartridgeDataBanking },
		{ "Altirra_CartridgeAddressBanking", ATTestAltirraCartridgeAddressBanking },
		{ "Altirra_CartridgeBountyBob", ATTestAltirraCartridgeBountyBob },
		{ "Altirra_CartridgeSIC", ATTestAltirraCartridgeSIC },
		{ "Altirra_CartridgeSC3D", ATTestAltirraCartridgeSC3D },
		{ "Altirra_CartridgeCPU", ATTestAltirraCartridgeCPU },
		{ "Altirra_CartridgeFlash", ATTestAltirraCartridgeFlash },
		{ "Altirra_CartridgeRAM", ATTestAltirraCartridgeRAM },
		{ "Altirra_CartridgeTheCart", ATTestAltirraCartridgeTheCart },
		{ "Altirra_CartridgeSnapshot", ATTestAltirraCartridgeSnapshot },
		{ "Altirra_CartridgeImages", ATTestAltirraCartridgeImages },
		{ "Altirra_CartridgeLifecycle", ATTestAltirraCartridgeLifecycle },
		{ "Altirra_CartridgeModes", ATTestAltirraCartridgeModes },
		{ "Altirra_CartridgeOSS", ATTestAltirraCartridgeOSS },
		{ "Altirra_CartridgeSmallROM", ATTestAltirraCartridgeSmallROM },
		{ "Altirra_CheatEngine", ATTestAltirraCheatEngine },
		{ "Altirra_Constants", ATTestAltirraConstants },
		{ "Altirra_CompatDB", ATTestAltirraCompatDB },
		{ "Altirra_CPUMemory", ATTestAltirraCPUMemory },
		{ "Altirra_CPUStates", ATTestAltirraCPUStates },
		{ "Altirra_Disasm6502", ATTestAltirraDisasm6502 },
		{ "Altirra_DisasmOtherCPUs", ATTestAltirraDisasmOtherCPUs },
		{ "Altirra_DisasmContext", ATTestAltirraDisasmContext },
		{ "Altirra_DisasmReferences", ATTestAltirraDisasmReferences },
		{ "Altirra_DisasmSymbols", ATTestAltirraDisasmSymbols },
		{ "Altirra_DisasmPrediction", ATTestAltirraDisasmPrediction },
		{ "Altirra_CPUVerifierAddressing", ATTestAltirraCPUVerifierAddressing },
		{ "Altirra_CPUVerifierStack", ATTestAltirraCPUVerifierStack },
		{ "Altirra_CPUVerifierInterrupts", ATTestAltirraCPUVerifierInterrupts },
		{ "Altirra_CPUVerifierKernel", ATTestAltirraCPUVerifierKernel },
		{ "Altirra_CPUVerifierMachine", ATTestAltirraCPUVerifierMachine },
		{ "Altirra_BreakpointPC", ATTestAltirraBreakpointPC },
		{ "Altirra_BreakpointInstructions", ATTestAltirraBreakpointInstructions },
		{ "Altirra_BreakpointTargets", ATTestAltirraBreakpointTargets },
		{ "Altirra_BreakpointMemory", ATTestAltirraBreakpointMemory },
		{ "Altirra_BreakpointRanges", ATTestAltirraBreakpointRanges },
		{ "Altirra_MainCPUBreakpoints", ATTestAltirraMainCPUBreakpoints },
		{ "Altirra_MainCPU6502", ATTestAltirraMainCPU6502 },
		{ "Altirra_MainCPU65C02", ATTestAltirraMainCPU65C02 },
		{ "Altirra_MainCPU816", ATTestAltirraMainCPU816 },
		{ "Altirra_MainCPUAcceleration", ATTestAltirraMainCPUAcceleration },
		{ "Altirra_MainCPUHistory", ATTestAltirraMainCPUHistory },
		{ "Altirra_MainCPUSnapshot", ATTestAltirraMainCPUSnapshot },
		{ "Altirra_MainCPUDebug", ATTestAltirraMainCPUDebug },
		{ "Altirra_MainCPUInitialExtendedRegisters", ATTestAltirraMainCPUInitialExtendedRegisters },
		{ "Altirra_MainCPUDiagnostics", ATTestAltirraMainCPUDiagnostics },
		{ "Altirra_CPULiveProfiler", ATTestAltirraCPULiveProfiler },
		{ "Altirra_CovoxMemory", ATTestAltirraCovoxMemory },
		{ "Altirra_CovoxAudio", ATTestAltirraCovoxAudio },
		{ "Altirra_CovoxSnapshot", ATTestAltirraCovoxSnapshot },
		{ "Altirra_CovoxDevice", ATTestAltirraCovoxDevice },
		{ "Altirra_SimCovox", ATTestAltirraSimCovox },
		{ "Altirra_SlightSIDTiming", ATTestAltirraSlightSIDTiming },
		{ "Altirra_SlightSIDEnvelopes", ATTestAltirraSlightSIDEnvelopes },
		{ "Altirra_SlightSIDWaveforms", ATTestAltirraSlightSIDWaveforms },
		{ "Altirra_SlightSIDFilters", ATTestAltirraSlightSIDFilters },
		{ "Altirra_SlightSIDDevice", ATTestAltirraSlightSIDDevice },
		{ "Altirra_MMUROM", ATTestAltirraMMUROM },
		{ "Altirra_MMUBanking", ATTestAltirraMMUBanking },
		{ "Altirra_MMUConnections", ATTestAltirraMMUConnections },
		{ "Altirra_MMUAxlon", ATTestAltirraMMUAxlon },
		{ "Altirra_MMUHighMemory", ATTestAltirraMMUHighMemory },
		{ "Altirra_MMULifecycle", ATTestAltirraMMULifecycle },
		{ "Altirra_PortDirections", ATTestAltirraPortDirections },
		{ "Altirra_PortTriggers", ATTestAltirraPortTriggers },
		{ "Altirra_PortPots", ATTestAltirraPortPots },
		{ "Altirra_PortTiming", ATTestAltirraPortTiming },
		{ "Altirra_PortLifecycle", ATTestAltirraPortLifecycle },
		{ "Altirra_LightPen", ATTestAltirraLightPen },
		{ "Altirra_InputRouting", ATTestAltirraInputRouting },
		{ "Altirra_Input5200", ATTestAltirraInput5200 },
		{ "Altirra_InputLightPen", ATTestAltirraInputLightPen },
		{ "Altirra_InputLifecycle", ATTestAltirraInputLifecycle },
		{ "Altirra_InputMouse", ATTestAltirraInputMouse },
		{ "Altirra_InputTrackball", ATTestAltirraInputTrackball },
		{ "Altirra_InputDriving", ATTestAltirraInputDriving },
		{ "Altirra_InputPaddle", ATTestAltirraInputPaddle },
		{ "Altirra_InputJoystick", ATTestAltirraInputJoystick },
		{ "Altirra_InputTablet", ATTestAltirraInputTablet },
		{ "Altirra_InputKeypad", ATTestAltirraInputKeypad },
		{ "Altirra_InputKeyboard", ATTestAltirraInputKeyboard },
		{ "Altirra_InputPowerPad", ATTestAltirraInputPowerPad },
		{ "Altirra_InputManagerButtons", ATTestAltirraInputManagerButtons },
		{ "Altirra_InputManagerModes", ATTestAltirraInputManagerModes },
		{ "Altirra_InputManagerFlags", ATTestAltirraInputManagerFlags },
		{ "Altirra_InputManagerMaps", ATTestAltirraInputManagerMaps },
		{ "Altirra_InputManagerUnits", ATTestAltirraInputManagerUnits },
		{ "Altirra_InputManagerPersistence", ATTestAltirraInputManagerPersistence },
		{ "Altirra_InputManagerAnalog", ATTestAltirraInputManagerAnalog },
		{ "Altirra_InputManagerPointers", ATTestAltirraInputManagerPointers },
		{ "Altirra_InputManagerWheel", ATTestAltirraInputManagerWheel },
		{ "Altirra_InputKeyNames", ATTestAltirraInputKeyNames },
		{ "Altirra_FirmwareTypes", ATTestAltirraFirmwareTypes },
		{ "Altirra_FirmwarePathIds", ATTestAltirraFirmwarePathIds },
		{ "Altirra_FirmwareInternal", ATTestAltirraFirmwareInternal },
		{ "Altirra_FirmwareCatalog", ATTestAltirraFirmwareCatalog },
		{ "Altirra_FirmwareFiles", ATTestAltirraFirmwareFiles },
		{ "Altirra_FirmwareVFS", ATTestAltirraFirmwareVFS },
		{ "Altirra_FirmwareCatalogCategories", ATTestAltirraFirmwareCatalogCategories },
		{ "Altirra_FirmwareCatalogNamesAndAliases", ATTestAltirraFirmwareCatalogNamesAndAliases },
		{ "Altirra_FirmwareCatalogSpecificLabels", ATTestAltirraFirmwareCatalogSpecificLabels },
		{ "Altirra_FirmwareScanDiscovery", ATTestAltirraFirmwareScanDiscovery },
		{ "Altirra_FirmwareScanFiltering", ATTestAltirraFirmwareScanFiltering },
		{ "Altirra_FirmwareScanApplyAndDuplicates", ATTestAltirraFirmwareScanApplyAndDuplicates },
		{ "Altirra_FirmwareScanSpecificAssignments", ATTestAltirraFirmwareScanSpecificAssignments },
		{ "Altirra_FirmwareScanCancellation", ATTestAltirraFirmwareScanCancellation },
		{ "Altirra_FirmwareSelectionAutoselectAndOwnership", ATTestAltirraFirmwareSelectionAutoselectAndOwnership },
		{ "Altirra_FirmwareSelectionKernelCompatibility", ATTestAltirraFirmwareSelectionKernelCompatibility },
		{ "Altirra_FirmwareSelectionBasicAndOrdering", ATTestAltirraFirmwareSelectionBasicAndOrdering },
		{ "Altirra_FirmwareSelectionRefresh", ATTestAltirraFirmwareSelectionRefresh },
		{ "Altirra_CassetteTransport", ATTestAltirraCassetteTransport },
		{ "Altirra_CassetteLifecycle", ATTestAltirraCassetteLifecycle },
		{ "Altirra_CassetteBlockRead", ATTestAltirraCassetteBlockRead },
		{ "Altirra_CassetteBlockWrite", ATTestAltirraCassetteBlockWrite },
		{ "Altirra_CassetteSerial", ATTestAltirraCassetteSerial },
		{ "Altirra_CassetteTurbo", ATTestAltirraCassetteTurbo },
		{ "Altirra_CassetteAudio", ATTestAltirraCassetteAudio },
		{ "Altirra_CassetteDetection", ATTestAltirraCassetteDetection },
		{ "Altirra_SIOCommandFrames", ATTestAltirraSIOCommandFrames },
		{ "Altirra_SIOTimedSend", ATTestAltirraSIOTimedSend },
		{ "Altirra_SIOReceive", ATTestAltirraSIOReceive },
		{ "Altirra_SIORawLines", ATTestAltirraSIORawLines },
		{ "Altirra_SIORawReentry", ATTestAltirraSIORawReentry },
		{ "Altirra_SIOAcceleration", ATTestAltirraSIOAcceleration },
		{ "Altirra_SIOAccelGuards", ATTestAltirraSIOAccelGuards },
		{ "Altirra_SIOHooksCassette", ATTestAltirraSIOHooksCassette },
		{ "Altirra_SIOSnapshot", ATTestAltirraSIOSnapshot },
		{ "Altirra_SIOLifecycle", ATTestAltirraSIOLifecycle },
		{ "Altirra_SIOClocks", ATTestAltirraSIOClocks },
		{ "Altirra_SIOSerialWire", ATTestAltirraSIOSerialWire },
		{ "Altirra_DiskInterfaceMedia", ATTestAltirraDiskInterfaceMedia },
		{ "Altirra_DiskInterfaceClients", ATTestAltirraDiskInterfaceClients },
		{ "Altirra_DiskInterfaceSwap", ATTestAltirraDiskInterfaceSwap },
		{ "Altirra_DiskInterfaceIndicators", ATTestAltirraDiskInterfaceIndicators },
		{ "Altirra_DiskInterfaceReentry", ATTestAltirraDiskInterfaceReentry },
		{ "Altirra_DiskInterfaceFiles", ATTestAltirraDiskInterfaceFiles },
		{ "Altirra_DiskInterfaceFolders", ATTestAltirraDiskInterfaceFolders },
		{ "Altirra_DiskInterfaceAutoFlush", ATTestAltirraDiskInterfaceAutoFlush },
		{ "Altirra_DiskInterfaceErrors", ATTestAltirraDiskInterfaceErrors },
		{ "Altirra_DiskInterfaceLifecycle", ATTestAltirraDiskInterfaceLifecycle },
		{ "Altirra_DiskStatus", ATTestAltirraDiskStatus },
		{ "Altirra_DiskReadWrite", ATTestAltirraDiskReadWrite },
		{ "Altirra_DiskProtection", ATTestAltirraDiskProtection },
		{ "Altirra_DiskPERCOM", ATTestAltirraDiskPERCOM },
		{ "Altirra_DiskFormat", ATTestAltirraDiskFormat },
		{ "Altirra_DiskHighSpeed", ATTestAltirraDiskHighSpeed },
		{ "Altirra_DiskWireRead", ATTestAltirraDiskWireRead },
		{ "Altirra_DiskWireWrite", ATTestAltirraDiskWireWrite },
		{ "Altirra_DiskPhantoms", ATTestAltirraDiskPhantoms },
		{ "Altirra_DiskWeakSectors", ATTestAltirraDiskWeakSectors },
		{ "Altirra_DiskHappyRAM", ATTestAltirraDiskHappyRAM },
		{ "Altirra_DiskSnapshot", ATTestAltirraDiskSnapshot },
		{ "Altirra_DiskAudioTrace", ATTestAltirraDiskAudioTrace },
		{ "Altirra_DiskLifecycle", ATTestAltirraDiskLifecycle },
		{ "Altirra_MemoryManager", ATTestAltirraMemoryManager },
		{ "Altirra_RTime8", ATTestAltirraRTime8 },
		{ "Altirra_RVerter", ATTestAltirraRVerter },
		{ "Altirra_SCSIDisk", ATTestAltirraSCSIDisk },
		{ "Altirra_ThePill", ATTestAltirraThePill },
		{ "Altirra_DebuggerSettings", ATTestAltirraDebuggerSettings },
		{ "Altirra_DiskTrace", ATTestAltirraDiskTrace },
		{ "Altirra_DiskProfile", ATTestAltirraDiskProfile },
		{ "Altirra_DiskVirtImageBase", ATTestAltirraDiskVirtImageBase },
		{ "Altirra_DiskVirtImage", ATTestAltirraDiskVirtImage },
		{ "Altirra_DiskVirtImageSDFS", ATTestAltirraDiskVirtImageSDFS },
		{ "Altirra_DirectoryWatcher", ATTestAltirraDirectoryWatcher },
		{ "Altirra_ErrorDecode", ATTestAltirraErrorDecode },
		{ "Altirra_FirmwareDetect", ATTestAltirraFirmwareDetect },
		{ "Altirra_FirmwareCompatibilityHardwareModes", ATTestAltirraFirmwareCompatibilityHardwareModes },
		{ "Altirra_FirmwareCompatibilityMemoryModes", ATTestAltirraFirmwareCompatibilityMemoryModes },
		{ "Altirra_InputDefs", ATTestAltirraInputDefs },
		{ "Altirra_InputMap", ATTestAltirraInputMap },
		{ "Altirra_CPUHookManager", ATTestAltirraCPUHookManager },
		{ "Altirra_IRQController", ATTestAltirraIRQController },
		{ "Altirra_HLEUtils", ATTestAltirraHLEUtils },
		{ "Altirra_GTIATables", ATTestAltirraGTIATables },
		{ "Altirra_GTIARenderer", ATTestAltirraGTIARenderer },
		{ "Altirra_HostDeviceUtils", ATTestAltirraHostDeviceUtils },
		{ "CoProc_8051OpcodeMatrix", ATTestCoProc8051OpcodeMatrix },
		{ "CoProc_65802ResetAndGoldenCycles", ATTestCoProc65802ResetAndGoldenCycles },
		{ "CoProc_65802NativeModesDirectPageAndStack", ATTestCoProc65802NativeModesDirectPageAndStack },
		{ "CoProc_65802BranchWrapAndReset", ATTestCoProc65802BranchWrapAndReset },
		{ "CoProc_65802BRKStackAndVector", ATTestCoProc65802BRKStackAndVector },
		{ "CoProc_65802History", ATTestCoProc65802History },
		{ "CoProc_65802BreakpointLifecycle", ATTestCoProc65802BreakpointLifecycle },
		{ "CoProc_65802SetExecStateNativeStackHigh", ATTestCoProc65802SetExecStateNativeStackHigh },
		{ "CoProc_65802SetExecStateNativeDecode", ATTestCoProc65802SetExecStateNativeDecode },
		{ "CoProc_8051PCWrap", ATTestCoProc8051PCWrap },
		{ "CoProc_8051Arithmetic", ATTestCoProc8051Arithmetic },
		{ "CoProc_8051Decimal", ATTestCoProc8051Decimal },
		{ "CoProc_8051MulDiv", ATTestCoProc8051MulDiv },
		{ "CoProc_8051StackEdges", ATTestCoProc8051StackEdges },
		{ "CoProc_8051PortPins", ATTestCoProc8051PortPins },
		{ "CoProc_8051Reserved", ATTestCoProc8051Reserved },
		{ "CoProc_8051TimerWidths", ATTestCoProc8051TimerWidths },
		{ "CoProc_8051TimerReload", ATTestCoProc8051TimerReload },
		{ "CoProc_8051TimerSplit", ATTestCoProc8051TimerSplit },
		{ "CoProc_8051TimerBaudSplit", ATTestCoProc8051TimerBaudSplit },
		{ "CoProc_8051TimerGate", ATTestCoProc8051TimerGate },
		{ "CoProc_8051TimerCounters", ATTestCoProc8051TimerCounters },
		{ "CoProc_8051TimerIRQ", ATTestCoProc8051TimerIRQ },
		{ "CoProc_8051InterruptCycles", ATTestCoProc8051InterruptCycles },
		{ "CoProc_8051PartialCycles", ATTestCoProc8051PartialCycles },
		{ "CoProc_8051TimerWrites", ATTestCoProc8051TimerWrites },
		{ "CoProc_8051INT1", ATTestCoProc8051INT1 },
		{ "CoProc_8051HistoryWrap", ATTestCoProc8051HistoryWrap },
		{ "CoProc_8051Reset", ATTestCoProc8051Reset },
		{ "CoProc_8051ExecState", ATTestCoProc8051ExecState },
		{ "CoProc_8051RegisterBanks", ATTestCoProc8051RegisterBanks },
		{ "CoProc_8051Stack", ATTestCoProc8051Stack },
		{ "CoProc_8051PortRMW", ATTestCoProc8051PortRMW },
		{ "CoProc_8051SerialIRQ", ATTestCoProc8051SerialIRQ },
		{ "CoProc_8051InterruptPriority", ATTestCoProc8051InterruptPriority },
		{ "CoProc_8051ExternalINT0", ATTestCoProc8051ExternalINT0 },
		{ "CoProc_8051Timer0Mode0", ATTestCoProc8051Timer0Mode0 },
		{ "Altirra_Printer1025UARTReceive", ATTestAltirraPrinter1025UARTReceive },
		{ "Altirra_Printer1025UARTRates", ATTestAltirraPrinter1025UARTRates },
		{ "Altirra_Printer1025UARTTruncate", ATTestAltirraPrinter1025UARTTruncate },
		{ "Altirra_Printer1025UARTTransmit", ATTestAltirraPrinter1025UARTTransmit },
		{ "Altirra_Printer1025UARTPrint", ATTestAltirraPrinter1025UARTPrint },
		{ "Altirra_Printer1025UARTComplete", ATTestAltirraPrinter1025UARTComplete },
		{ "Altirra_Printer1025Command", ATTestAltirraPrinter1025Command },
		{ "Altirra_Printer1025CommandReset", ATTestAltirraPrinter1025CommandReset },
		{ "Altirra_Printer1025DebugHistory", ATTestAltirraPrinter1025DebugHistory },
		{ "Altirra_Printer1025DebugCalls", ATTestAltirraPrinter1025DebugCalls },
		{ "Altirra_Printer1025ResetShutdown", ATTestAltirraPrinter1025ResetShutdown },
		{ "Altirra_Printer1029ReceiveIdle", ATTestAltirraPrinter1029ReceiveIdle },
		{ "Altirra_Printer1029ReceiveBits", ATTestAltirraPrinter1029ReceiveBits },
		{ "Altirra_Printer1029ReceiveTruncate", ATTestAltirraPrinter1029ReceiveTruncate },
		{ "Altirra_Printer1029ReceiveReset", ATTestAltirraPrinter1029ReceiveReset },
		{ "Altirra_Printer1029ZeroRate", ATTestAltirraPrinter1029ZeroRate },
		{ "Altirra_Printer1029Transmit", ATTestAltirraPrinter1029Transmit },
		{ "Altirra_Printer1029RoundTrip", ATTestAltirraPrinter1029RoundTrip },
		{ "Altirra_Printer1029CommandReset", ATTestAltirraPrinter1029CommandReset },
		{ "Altirra_Printer1029ReadyIRQ", ATTestAltirraPrinter1029ReadyIRQ },
		{ "Altirra_Printer1029DebugHistory", ATTestAltirraPrinter1029DebugHistory },
		{ "Altirra_Printer1029DebugCalls", ATTestAltirraPrinter1029DebugCalls },
		{ "Altirra_Printer1029ResetShutdown", ATTestAltirraPrinter1029ResetShutdown },
		{ "CoProc_8048TimerPrescaler", ATTestCoProc8048TimerPrescaler },
		{ "CoProc_8048TimerIRQEnable", ATTestCoProc8048TimerIRQEnable },
		{ "CoProc_8048ProgramBanks", ATTestCoProc8048ProgramBanks },
		{ "CoProc_8048IRQBanks", ATTestCoProc8048IRQBanks },
		{ "CoProc_8048IRQStatus", ATTestCoProc8048IRQStatus },
		{ "Altirra_Video1090Layout", ATTestAltirraVideo1090Layout },
		{ "Altirra_Video1090Glyphs", ATTestAltirraVideo1090Glyphs },
		{ "Altirra_Video1090ScrollWrap", ATTestAltirraVideo1090ScrollWrap },
		{ "Altirra_Video1090CharsetReload", ATTestAltirraVideo1090CharsetReload },
		{ "Altirra_Video1090BlankCharset", ATTestAltirraVideo1090BlankCharset },
		{ "Altirra_Video1090Invalidation", ATTestAltirraVideo1090Invalidation },
		{ "Altirra_Video1090Cursor", ATTestAltirraVideo1090Cursor },
		{ "Altirra_Video1090CursorWrap", ATTestAltirraVideo1090CursorWrap },
		{ "Altirra_Video1090ResetImage", ATTestAltirraVideo1090ResetImage },
		{ "Altirra_Video1090Text", ATTestAltirraVideo1090Text },
		{ "Altirra_Video1090TextBounds", ATTestAltirraVideo1090TextBounds },
		{ "Altirra_Video1090Caret", ATTestAltirraVideo1090Caret },
		{ "Altirra_Video1090Timing", ATTestAltirraVideo1090Timing },
		{ "Altirra_Video1090Interfaces", ATTestAltirraVideo1090Interfaces },
		{ "Altirra_Video1090Firmware", ATTestAltirraVideo1090Firmware },
		{ "Altirra_Video1090PBI", ATTestAltirraVideo1090PBI },
		{ "Altirra_Video1090Registers", ATTestAltirraVideo1090Registers },
		{ "Altirra_Video1090VRAMApertures", ATTestAltirraVideo1090VRAMApertures },
		{ "Altirra_Video1090Activity", ATTestAltirraVideo1090Activity },
		{ "Altirra_Video1090CPUFirmware", ATTestAltirraVideo1090CPUFirmware },
		{ "Altirra_Video1090ResetShutdown", ATTestAltirraVideo1090ResetShutdown },
		{ "Altirra_VideoBit3Layout", ATTestAltirraVideoBit3Layout },
		{ "Altirra_VideoBit3Glyphs", ATTestAltirraVideoBit3Glyphs },
		{ "Altirra_VideoBit3ScrollWrap", ATTestAltirraVideoBit3ScrollWrap },
		{ "Altirra_VideoBit3CharsetReload", ATTestAltirraVideoBit3CharsetReload },
		{ "Altirra_VideoBit3BlankCharset", ATTestAltirraVideoBit3BlankCharset },
		{ "Altirra_VideoBit3Blanking", ATTestAltirraVideoBit3Blanking },
		{ "Altirra_VideoBit3Invalidation", ATTestAltirraVideoBit3Invalidation },
		{ "Altirra_VideoBit3Cursor", ATTestAltirraVideoBit3Cursor },
		{ "Altirra_VideoBit3CursorWrap", ATTestAltirraVideoBit3CursorWrap },
		{ "Altirra_VideoBit3Text", ATTestAltirraVideoBit3Text },
		{ "Altirra_VideoBit3TextBounds", ATTestAltirraVideoBit3TextBounds },
		{ "Altirra_VideoBit3Caret", ATTestAltirraVideoBit3Caret },
		{ "Altirra_VideoBit3Timing", ATTestAltirraVideoBit3Timing },
		{ "Altirra_VideoBit3LargeGeometry", ATTestAltirraVideoBit3LargeGeometry },
		{ "Altirra_VideoBit3FullCell", ATTestAltirraVideoBit3FullCell },
		{ "Altirra_VideoBit3PaddedRows", ATTestAltirraVideoBit3PaddedRows },
		{ "Altirra_VideoBit3EmptyGeometry", ATTestAltirraVideoBit3EmptyGeometry },
		{ "Altirra_VideoBit3ResetImage", ATTestAltirraVideoBit3ResetImage },
		{ "Altirra_VideoBit3Interfaces", ATTestAltirraVideoBit3Interfaces },
		{ "Altirra_VideoBit3Firmware", ATTestAltirraVideoBit3Firmware },
		{ "Altirra_VideoBit3ROMBanks", ATTestAltirraVideoBit3ROMBanks },
		{ "Altirra_VideoBit3RegistersAndVRAM", ATTestAltirraVideoBit3RegistersAndVRAM },
		{ "Altirra_VideoBit3ControlStatus", ATTestAltirraVideoBit3ControlStatus },
		{ "Altirra_VideoBit3CPUROM", ATTestAltirraVideoBit3CPUROM },
		{ "Altirra_VideoBit3ResetShutdown", ATTestAltirraVideoBit3ResetShutdown },
		{ "Altirra_Interface850Interfaces", ATTestAltirraInterface850Interfaces },
		{ "Altirra_Interface850Buses", ATTestAltirraInterface850Buses },
		{ "Altirra_Interface850Settings", ATTestAltirraInterface850Settings },
		{ "Altirra_Interface850Firmware", ATTestAltirraInterface850Firmware },
		{ "Altirra_Interface850ROMExecution", ATTestAltirraInterface850ROMExecution },
		{ "Altirra_Interface850MemoryBanks", ATTestAltirraInterface850MemoryBanks },
		{ "Altirra_Interface850MemoryAliases", ATTestAltirraInterface850MemoryAliases },
		{ "Altirra_Interface850ROMMirrors", ATTestAltirraInterface850ROMMirrors },
		{ "Altirra_Interface850RIOTRegisters", ATTestAltirraInterface850RIOTRegisters },
		{ "Altirra_Interface850RIOTTimers", ATTestAltirraInterface850RIOTTimers },
		{ "Altirra_Interface850DebugHistory", ATTestAltirraInterface850DebugHistory },
		{ "Altirra_Interface850StepOverOut", ATTestAltirraInterface850StepOverOut },
		{ "Altirra_Interface850SerialStatus", ATTestAltirraInterface850SerialStatus },
		{ "Altirra_Interface850ControlLines", ATTestAltirraInterface850ControlLines },
		{ "Altirra_Interface850Parallel", ATTestAltirraInterface850Parallel },
		{ "Altirra_Interface850SerialTransmit", ATTestAltirraInterface850SerialTransmit },
		{ "Altirra_Interface850BaudRates", ATTestAltirraInterface850BaudRates },
		{ "Altirra_Interface850AutoBaud", ATTestAltirraInterface850AutoBaud },
		{ "Altirra_Interface850Framing", ATTestAltirraInterface850Framing },
		{ "Altirra_Interface850ShortStart", ATTestAltirraInterface850ShortStart },
		{ "Altirra_Interface850SerialReceive", ATTestAltirraInterface850SerialReceive },
		{ "Altirra_Interface850ReceiveQueue", ATTestAltirraInterface850ReceiveQueue },
		{ "Altirra_Interface850ReceiveReset", ATTestAltirraInterface850ReceiveReset },
		{ "Altirra_Interface850Detach", ATTestAltirraInterface850Detach },
		{ "Altirra_Interface850SIOReceive", ATTestAltirraInterface850SIOReceive },
		{ "Altirra_Interface850SIOReset", ATTestAltirraInterface850SIOReset },
		{ "Altirra_Interface850SIOTransmit", ATTestAltirraInterface850SIOTransmit },
		{ "Altirra_Interface850ConcurrentReceive", ATTestAltirraInterface850ConcurrentReceive },
		{ "Altirra_Interface850ZeroRate", ATTestAltirraInterface850ZeroRate },
		{ "Altirra_Interface850Shutdown", ATTestAltirraInterface850Shutdown },
		{ "Altirra_Interface850RoundTrip", ATTestAltirraInterface850RoundTrip },
		{ "Altirra_Interface850ResetInputs", ATTestAltirraInterface850ResetInputs },
		{ "Altirra_BlackBoxFloppyRead", ATTestAltirraBlackBoxFloppyRead },
		{ "Altirra_BlackBoxFloppyWrite", ATTestAltirraBlackBoxFloppyWrite },
		{ "Altirra_BlackBoxFloppyCPUTransfer", ATTestAltirraBlackBoxFloppyCPUTransfer },
		{ "Altirra_BlackBoxFloppyDriveSelect", ATTestAltirraBlackBoxFloppyDriveSelect },
		{ "Altirra_BlackBoxFloppySideMappings", ATTestAltirraBlackBoxFloppySideMappings },
		{ "Altirra_BlackBoxFloppyWriteProtect", ATTestAltirraBlackBoxFloppyWriteProtect },
		{ "Altirra_BlackBoxFloppyMediaChange", ATTestAltirraBlackBoxFloppyMediaChange },
		{ "Altirra_BlackBoxFloppySeek", ATTestAltirraBlackBoxFloppySeek },
		{ "Altirra_BlackBoxFloppyManualIndex", ATTestAltirraBlackBoxFloppyManualIndex },
		{ "Altirra_BlackBoxFloppyLiveRemap", ATTestAltirraBlackBoxFloppyLiveRemap },
		{ "Altirra_BlackBoxFloppyFastSync", ATTestAltirraBlackBoxFloppyFastSync },
		{ "Altirra_BlackBoxFloppyAudioToggle", ATTestAltirraBlackBoxFloppyAudioToggle },
		{ "Emulation_VIAPorts", ATTestEmulationVIAPorts },
		{ "Emulation_VIALatches", ATTestEmulationVIALatches },
		{ "Emulation_VIAEdges", ATTestEmulationVIAEdges },
		{ "Emulation_VIASecondaryEdges", ATTestEmulationVIASecondaryEdges },
		{ "Emulation_VIANoHandshake", ATTestEmulationVIANoHandshake },
		{ "Emulation_VIAHandshake", ATTestEmulationVIAHandshake },
		{ "Emulation_VIATimer1", ATTestEmulationVIATimer1 },
		{ "Emulation_ACIA6551Reset", ATTestEmulationACIA6551Reset },
		{ "Altirra_BlackBoxInterfaces", ATTestAltirraBlackBoxInterfaces },
		{ "Altirra_MIOInterfaces", ATTestAltirraMIOInterfaces },
		{ "Altirra_IDEGeometry", ATTestAltirraIDEGeometry },
		{ "Altirra_IDESoloSlave", ATTestAltirraIDESoloSlave },
		{ "Altirra_XELCFInterfaces", ATTestAltirraXELCFInterfaces },
		{ "Altirra_RapidusFlashHighRead", ATTestAltirraRapidusFlashHighRead },
		{ "Altirra_RapidusFlashID", ATTestAltirraRapidusFlashID },
		{ "Altirra_RapidusFlashLowID", ATTestAltirraRapidusFlashLowID },
		{ "Altirra_RapidusFlashCrossWindow", ATTestAltirraRapidusFlashCrossWindow },
		{ "Altirra_RapidusFlashHighProgram", ATTestAltirraRapidusFlashHighProgram },
		{ "Altirra_RapidusFlashLowProgram", ATTestAltirraRapidusFlashLowProgram },
		{ "Altirra_RapidusFlashErase", ATTestAltirraRapidusFlashErase },
		{ "Altirra_RapidusFirmwareDirty", ATTestAltirraRapidusFirmwareDirty },
		{ "Altirra_RapidusNoIndicators", ATTestAltirraRapidusNoIndicators },
		{ "Altirra_RapidusEEPROMReadWrite", ATTestAltirraRapidusEEPROMReadWrite },
		{ "Altirra_RapidusEEPROMWrap", ATTestAltirraRapidusEEPROMWrap },
		{ "Altirra_RapidusEEPROMIgnore", ATTestAltirraRapidusEEPROMIgnore },
		{ "Altirra_RapidusEEPROMPersistence", ATTestAltirraRapidusEEPROMPersistence },
		{ "Altirra_RapidusEEPROMReset", ATTestAltirraRapidusEEPROMReset },
		{ "Altirra_RapidusSRAM", ATTestAltirraRapidusSRAM },
		{ "Altirra_RapidusSRAMWriteThrough", ATTestAltirraRapidusSRAMWriteThrough },
		{ "Altirra_RapidusFastMem0", ATTestAltirraRapidusFastMem0 },
		{ "Altirra_RapidusSRAMHardwareWindow", ATTestAltirraRapidusSRAMHardwareWindow },
		{ "Altirra_RapidusSRAMPB4", ATTestAltirraRapidusSRAMPB4 },
		{ "Altirra_RapidusSRAMBasic", ATTestAltirraRapidusSRAMBasic },
		{ "Altirra_RapidusSRAMSelfTest", ATTestAltirraRapidusSRAMSelfTest },
		{ "Altirra_RapidusExtendedSRAM", ATTestAltirraRapidusExtendedSRAM },
		{ "Altirra_RapidusLinearSDRAM", ATTestAltirraRapidusLinearSDRAM },
		{ "Altirra_RapidusBankedSDRAM", ATTestAltirraRapidusBankedSDRAM },
		{ "Altirra_RapidusBankZeroWrap", ATTestAltirraRapidusBankZeroWrap },
		{ "Altirra_RapidusKernelOverride", ATTestAltirraRapidusKernelOverride },
		{ "Altirra_RapidusKernelPreLock", ATTestAltirraRapidusKernelPreLock },
		{ "Altirra_RapidusHardwareMirror", ATTestAltirraRapidusHardwareMirror },
		{ "Altirra_RapidusHardwareProtect", ATTestAltirraRapidusHardwareProtect },
		{ "Altirra_RapidusCPU6502", ATTestAltirraRapidusCPU6502 },
		{ "Altirra_RapidusCPU816", ATTestAltirraRapidusCPU816 },
		{ "Altirra_RapidusCPUFastSRAM", ATTestAltirraRapidusCPUFastSRAM },
		{ "Altirra_U1MBStateRegisters", ATTestAltirraU1MBStateRegisters },
		{ "Altirra_U1MBStatePBIEnable", ATTestAltirraU1MBStatePBIEnable },
		{ "Altirra_U1MBStatePBIBank", ATTestAltirraU1MBStatePBIBank },
		{ "Altirra_U1MBStateSDXModule", ATTestAltirraU1MBStateSDXModule },
		{ "Altirra_U1MBStateHooks", ATTestAltirraU1MBStateHooks },
		{ "Altirra_U1MBStateMissing", ATTestAltirraU1MBStateMissing },
		{ "Altirra_U1MBStateColdFlag", ATTestAltirraU1MBStateColdFlag },
		{ "Altirra_U1MBStateLegacy", ATTestAltirraU1MBStateLegacy },
		{ "Altirra_U1MBStateVersion", ATTestAltirraU1MBStateVersion },
		{ "Altirra_U1MBStateAccuracy", ATTestAltirraU1MBStateAccuracy },
		{ "Altirra_U1MBStateExternalCart", ATTestAltirraU1MBStateExternalCart },
		{ "Altirra_U1MBInterfaces", ATTestAltirraU1MBInterfaces },
		{ "Altirra_U1MBResetDefaults", ATTestAltirraU1MBResetDefaults },
		{ "Altirra_U1MBSdxBanks", ATTestAltirraU1MBSdxBanks },
		{ "Altirra_U1MBMemoryModes", ATTestAltirraU1MBMemoryModes },
		{ "Altirra_U1MBKernelBanks", ATTestAltirraU1MBKernelBanks },
		{ "Altirra_U1MBBasicBanks", ATTestAltirraU1MBBasicBanks },
		{ "Altirra_U1MBGameBanks", ATTestAltirraU1MBGameBanks },
		{ "Altirra_U1MBPreLockBanks", ATTestAltirraU1MBPreLockBanks },
		{ "Altirra_U1MBConfigLock", ATTestAltirraU1MBConfigLock },
		{ "Altirra_U1MBColdFlag", ATTestAltirraU1MBColdFlag },
		{ "Altirra_U1MBSignalsAndPages", ATTestAltirraU1MBSignalsAndPages },
		{ "Altirra_U1MBIORAM", ATTestAltirraU1MBIORAM },
		{ "Altirra_U1MBPIADecode", ATTestAltirraU1MBPIADecode },
		{ "Altirra_U1MBPBIMapping", ATTestAltirraU1MBPBIMapping },
		{ "Altirra_U1MBPBIRAM", ATTestAltirraU1MBPBIRAM },
		{ "Altirra_U1MBExternalCart", ATTestAltirraU1MBExternalCart },
		{ "Altirra_U1MBPBIButton", ATTestAltirraU1MBPBIButton },
		{ "Altirra_U1MBWarmReset", ATTestAltirraU1MBWarmReset },
		{ "Altirra_U1MBCPU", ATTestAltirraU1MBCPU },
		{ "Altirra_U1MBShutdown", ATTestAltirraU1MBShutdown },
		{ "Altirra_U1MBUninitialized", ATTestAltirraU1MBUninitialized },
		{ "Altirra_U1MBDestruction", ATTestAltirraU1MBDestruction },
		{ "Altirra_U1MBFirmwareLoad", ATTestAltirraU1MBFirmwareLoad },
		{ "Altirra_U1MBFirmwareManager", ATTestAltirraU1MBFirmwareManager },
		{ "Altirra_U1MBFlashIdentification", ATTestAltirraU1MBFlashIdentification },
		{ "Altirra_U1MBFlashProgram", ATTestAltirraU1MBFlashProgram },
		{ "Altirra_U1MBFlashProtect", ATTestAltirraU1MBFlashProtect },
		{ "Altirra_U1MBFlashSave", ATTestAltirraU1MBFlashSave },
		{ "Altirra_U1MBFlashErase", ATTestAltirraU1MBFlashErase },
		{ "Altirra_U1MBFlashKernelWindows", ATTestAltirraU1MBFlashKernelWindows },
		{ "Altirra_U1MBFlashBasicGame", ATTestAltirraU1MBFlashBasicGame },
		{ "Altirra_U1MBFlashPreLockKernel", ATTestAltirraU1MBFlashPreLockKernel },
		{ "Altirra_U1MBFlashPreLockBasicGame", ATTestAltirraU1MBFlashPreLockBasicGame },
		{ "Altirra_U1MBFlashControlShadows", ATTestAltirraU1MBFlashControlShadows },
		{ "Altirra_U1MBFlashDebugPeek", ATTestAltirraU1MBFlashDebugPeek },
		{ "Altirra_U1MBFlashColdReset", ATTestAltirraU1MBFlashColdReset },
		{ "Altirra_U1MBNoIndicators", ATTestAltirraU1MBNoIndicators },
		{ "Altirra_U1MBRTCSerialPolarities", ATTestAltirraU1MBRTCSerialPolarities },
		{ "Altirra_U1MBRTCNVRAMRangeAndWrap", ATTestAltirraU1MBRTCNVRAMRangeAndWrap },
		{ "Altirra_U1MBRTCAbortedTransfers", ATTestAltirraU1MBRTCAbortedTransfers },
		{ "Altirra_U1MBRTCAccessAfterConfigLock", ATTestAltirraU1MBRTCAccessAfterConfigLock },
		{ "Altirra_U1MBRTCProfilePersistence", ATTestAltirraU1MBRTCProfilePersistence },
		{ "Altirra_U1MBRTCResetPreservesUserRAM", ATTestAltirraU1MBRTCResetPreservesUserRAM },
		{ "Altirra_U1MBRTCDiagnostics", ATTestAltirraU1MBRTCDiagnostics },
		{ "Altirra_AudioMonitorAttach", ATTestAltirraAudioMonitorAttach },
		{ "Altirra_AudioMonitorRegisters", ATTestAltirraAudioMonitorRegisters },
		{ "Altirra_AudioMonitorChannels", ATTestAltirraAudioMonitorChannels },
		{ "Altirra_AudioMonitorNTSC", ATTestAltirraAudioMonitorNTSC },
		{ "Altirra_AudioMonitorPAL", ATTestAltirraAudioMonitorPAL },
		{ "Altirra_AudioMonitorOverflow", ATTestAltirraAudioMonitorOverflow },
		{ "Altirra_AudioMonitorTone", ATTestAltirraAudioMonitorTone },
		{ "Altirra_AudioMonitorMixedBuffer", ATTestAltirraAudioMonitorMixedBuffer },
		{ "Altirra_AudioMonitorMixedRetrigger", ATTestAltirraAudioMonitorMixedRetrigger },
		{ "Altirra_AudioMonitorPreconfigured", ATTestAltirraAudioMonitorPreconfigured },
		{ "Altirra_AudioMonitorRebind", ATTestAltirraAudioMonitorRebind },
		{ "Altirra_AudioMonitorRebindBackend", ATTestAltirraAudioMonitorRebindBackend },
		{ "Altirra_AudioMonitorStereo", ATTestAltirraAudioMonitorStereo },
		{ "Altirra_AudioMonitorShutdown", ATTestAltirraAudioMonitorShutdown },
		{ "Altirra_AudioMonitorDestruction", ATTestAltirraAudioMonitorDestruction },
		{ "Altirra_AudioMonitorHeadless", ATTestAltirraAudioMonitorHeadless },
		{ "Altirra_AudioMonitorReentrantDetach", ATTestAltirraAudioMonitorReentrantDetach },
		{ "Altirra_AudioMonitorInactive", ATTestAltirraAudioMonitorInactive },
		{ "Altirra_VGMHeaderAndClock", ATTestAltirraVGMHeaderAndClock },
		{ "Altirra_VGMRejectsInvalidHeader", ATTestAltirraVGMRejectsInvalidHeader },
		{ "Altirra_VGMPlaybackTiming", ATTestAltirraVGMPlaybackTiming },
		{ "Altirra_VGMStereoTiming", ATTestAltirraVGMStereoTiming },
		{ "Altirra_VGMControlAndDuration", ATTestAltirraVGMControlAndDuration },
		{ "Altirra_VGMTruncatedCommand", ATTestAltirraVGMTruncatedCommand },
		{ "Altirra_VGMWaitCodesAndSkippedCommands", ATTestAltirraVGMWaitCodesAndSkippedCommands },
		{ "Altirra_VGMPCMRAMSkip", ATTestAltirraVGMPCMRAMSkip },
		{ "Altirra_VGMDACWait", ATTestAltirraVGMDACWait },
		{ "Altirra_VGMReservedCommands", ATTestAltirraVGMReservedCommands },
		{ "Altirra_VGMReloadResetAndShutdown", ATTestAltirraVGMReloadResetAndShutdown },
		{ "Altirra_VGMEqualTimeOrder", ATTestAltirraVGMEqualTimeOrder },
		{ "Altirra_VGMDurationHours", ATTestAltirraVGMDurationHours },
		{ "Altirra_VGMLongDuration", ATTestAltirraVGMLongDuration },
		{ "Altirra_VGMTrailingWait", ATTestAltirraVGMTrailingWait },
		{ "Altirra_VGMReloadWhilePlaying", ATTestAltirraVGMReloadWhilePlaying },
		{ "Altirra_VGMFailedLoad", ATTestAltirraVGMFailedLoad },
		{ "Altirra_VGMDestruction", ATTestAltirraVGMDestruction },
		{ "Altirra_VGMUninitialized", ATTestAltirraVGMUninitialized },
		{ "Altirra_VGMControlCPU", ATTestAltirraVGMControlCPU },
		{ "Altirra_VGMCompressedMedia", ATTestAltirraVGMCompressedMedia },
		{ "Altirra_1400XLModemIncoming", ATTestAltirra1400XLModemIncoming },
		{ "Altirra_1400XLModemSerialTransfer", ATTestAltirra1400XLModemSerialTransfer },
		{ "Altirra_1400XLModemPulseDial", ATTestAltirra1400XLModemPulseDial },
		{ "Altirra_1400XLModemQueuedShutdown", ATTestAltirra1400XLModemQueuedShutdown },
		{ "Altirra_1450FullCPU", ATTestAltirra1450FullCPU },
		{ "Altirra_1450FullPorts", ATTestAltirra1450FullPorts },
		{ "Altirra_1450FullRAM", ATTestAltirra1450FullRAM },
		{ "Altirra_1450FullLatchEcho", ATTestAltirra1450FullLatchEcho },
		{ "Altirra_1450FullBusyGate", ATTestAltirra1450FullBusyGate },
		{ "Altirra_1450FullAttention", ATTestAltirra1450FullAttention },
		{ "Altirra_1450FullBusCapacitance", ATTestAltirra1450FullBusCapacitance },
		{ "Altirra_1450FullFDCRegisters", ATTestAltirra1450FullFDCRegisters },
		{ "Altirra_1450FullWriteProtect", ATTestAltirra1450FullWriteProtect },
		{ "Altirra_1450FullDriveSelect", ATTestAltirra1450FullDriveSelect },
		{ "Altirra_1450FullReadSector", ATTestAltirra1450FullReadSector },
		{ "Altirra_1450FullWriteSector", ATTestAltirra1450FullWriteSector },
		{ "Altirra_1450FullSeek", ATTestAltirra1450FullSeek },
		{ "Altirra_1450FullHeadReset", ATTestAltirra1450FullHeadReset },
		{ "Altirra_1450FullMediaChange", ATTestAltirra1450FullMediaChange },
		{ "Altirra_1450FullMediaRemoval", ATTestAltirra1450FullMediaRemoval },
		{ "Altirra_1450FullShutdownLive", ATTestAltirra1450FullShutdownLive },
		{ "Altirra_1450FullHistory", ATTestAltirra1450FullHistory },
		{ "Altirra_1450FullDebugStep", ATTestAltirra1450FullDebugStep },
		{ "Altirra_1450ImageSupport", ATTestAltirra1450ImageSupport },
		{ "Altirra_1450Audio", ATTestAltirra1450Audio },
		{ "Altirra_1450Uninitialized", ATTestAltirra1450Uninitialized },
		{ "Altirra_1450MissingServices", ATTestAltirra1450MissingServices },
		{ "Altirra_1450VerifyDelay", ATTestAltirra1450VerifyDelay },
		{ "Altirra_1450DirtyNotification", ATTestAltirra1450DirtyNotification },
		{ "Altirra_1450AttentionBridge", ATTestAltirra1450AttentionBridge },
		{ "Altirra_Modem1030FullUninitialized", ATTestAltirraModem1030FullUninitialized },
		{ "Altirra_Modem1030FullMissingServices", ATTestAltirraModem1030FullMissingServices },
		{ "Altirra_Modem1030FullDestruction", ATTestAltirraModem1030FullDestruction },
		{ "Altirra_SX212NetworkCIOReceive", ATTestAltirraSX212NetworkCIOReceive },
		{ "Altirra_SX212NetworkCIOTransmit", ATTestAltirraSX212NetworkCIOTransmit },
		{ "Altirra_SX212NetworkSIOReceive", ATTestAltirraSX212NetworkSIOReceive },
		{ "Altirra_SX212NetworkSIOTransmit", ATTestAltirraSX212NetworkSIOTransmit },
		{ "Altirra_SX212NetworkInputTranslation", ATTestAltirraSX212NetworkInputTranslation },
		{ "Altirra_SX212NetworkOutputTranslation", ATTestAltirraSX212NetworkOutputTranslation },
		{ "Altirra_SX212NetworkOutputParity", ATTestAltirraSX212NetworkOutputParity },
		{ "Altirra_SX212NetworkLFBackpressure", ATTestAltirraSX212NetworkLFBackpressure },
		{ "Altirra_SX212NetworkCarrierStatus", ATTestAltirraSX212NetworkCarrierStatus },
		{ "Altirra_SX212NetworkSpeedStatus", ATTestAltirraSX212NetworkSpeedStatus },
		{ "Altirra_SX212NetworkHangup", ATTestAltirraSX212NetworkHangup },
		{ "Altirra_SX212NetworkReinitialize", ATTestAltirraSX212NetworkReinitialize },
		{ "Altirra_SX212NetworkReset", ATTestAltirraSX212NetworkReset },
		{ "Altirra_SX212NetworkQueuedShutdown", ATTestAltirraSX212NetworkQueuedShutdown },
		{ "Altirra_SX212NetworkCIOUnthrottled", ATTestAltirraSX212NetworkCIOUnthrottled },
		{ "Altirra_SX212NetworkInputBackpressure", ATTestAltirraSX212NetworkInputBackpressure },
		{ "Altirra_SX212NetworkModeSwitch", ATTestAltirraSX212NetworkModeSwitch },
		{ "Altirra_SX212NetworkOutgoing", ATTestAltirraSX212NetworkOutgoing },
		{ "Altirra_UIStatusDefaults", ATTestAltirraUIStatusDefaults },
		{ "Altirra_UIAudioStatusLines", ATTestAltirraUIAudioStatusLines },
		{ "Altirra_KeyboardAlphabet", ATTestAltirraKeyboardAlphabet },
		{ "Altirra_KeyboardText", ATTestAltirraKeyboardText },
		{ "Altirra_KeyboardNames", ATTestAltirraKeyboardNames },
		{ "Altirra_UIWatchFormatting", ATTestAltirraUIWatchFormatting },
		{ "Altirra_ExpressionArithmetic", ATTestAltirraExpressionArithmetic },
		{ "Altirra_ExpressionIntegerEdges", ATTestAltirraExpressionIntegerEdges },
		{ "Altirra_ExpressionBases", ATTestAltirraExpressionBases },
		{ "Altirra_ExpressionLogical", ATTestAltirraExpressionLogical },
		{ "Altirra_ExpressionConditional", ATTestAltirraExpressionConditional },
		{ "Altirra_ExpressionMissingContext", ATTestAltirraExpressionMissingContext },
		{ "Altirra_ExpressionRegistersAndCache", ATTestAltirraExpressionRegistersAndCache },
		{ "Altirra_ExpressionMemory", ATTestAltirraExpressionMemory },
		{ "Altirra_ExpressionMemoryBoundaries", ATTestAltirraExpressionMemoryBoundaries },
		{ "Altirra_ExpressionReturnAddresses", ATTestAltirraExpressionReturnAddresses },
		{ "Altirra_ExpressionHostVariables", ATTestAltirraExpressionHostVariables },
		{ "Altirra_ExpressionSymbolsAndSpaces", ATTestAltirraExpressionSymbolsAndSpaces },
		{ "Altirra_ExpressionImmediate", ATTestAltirraExpressionImmediate },
		{ "Altirra_ExpressionMalformed", ATTestAltirraExpressionMalformed },
		{ "Altirra_ExpressionRoundTrip", ATTestAltirraExpressionRoundTrip },
		{ "Altirra_ExpressionClone", ATTestAltirraExpressionClone },
		{ "Altirra_AssemblerLifecycle", ATTestAltirraAssemblerLifecycle },
		{ "Altirra_Assembler6502", ATTestAltirraAssembler6502 },
		{ "Altirra_Assembler65C02", ATTestAltirraAssembler65C02 },
		{ "Altirra_Assembler65C816", ATTestAltirraAssembler65C816 },
		{ "Altirra_AssemblerWidths", ATTestAltirraAssemblerWidths },
		{ "Altirra_AssemblerBranches", ATTestAltirraAssemblerBranches },
		{ "Altirra_AssemblerLabels", ATTestAltirraAssemblerLabels },
		{ "Altirra_AssemblerExpressions", ATTestAltirraAssemblerExpressions },
		{ "Altirra_AssemblerOriginAndStacking", ATTestAltirraAssemblerOriginAndStacking },
		{ "Altirra_AssemblerRepeatPseudos", ATTestAltirraAssemblerRepeatPseudos },
		{ "Altirra_AssemblerSkipPseudos", ATTestAltirraAssemblerSkipPseudos },
		{ "Altirra_AssemblerJumpPseudos", ATTestAltirraAssemblerJumpPseudos },
		{ "Altirra_AssemblerArithmeticPseudos", ATTestAltirraAssemblerArithmeticPseudos },
		{ "Altirra_AssemblerMoves", ATTestAltirraAssemblerMoves },
		{ "Altirra_AssemblerWideCompare", ATTestAltirraAssemblerWideCompare },
		{ "Altirra_AssemblerErrorsAtomic", ATTestAltirraAssemblerErrorsAtomic },
		{ "Altirra_AssemblerMetadataAtomic", ATTestAltirraAssemblerMetadataAtomic },
		{ "Altirra_AssemblerReentry", ATTestAltirraAssemblerReentry },
		{ "Altirra_AssemblerReleaseDuringOutput", ATTestAltirraAssemblerReleaseDuringOutput },
		{ "Altirra_AssemblerProductionCPU", ATTestAltirraAssemblerProductionCPU },
		{ "Altirra_AssemblerProductionArithmetic", ATTestAltirraAssemblerProductionArithmetic },
		{ "Altirra_AssemblerProductionWide", ATTestAltirraAssemblerProductionWide },
		{ "Altirra_AssemblerProductionPostincrement", ATTestAltirraAssemblerProductionPostincrement },
		{ "Altirra_AssemblerProductionMachine", ATTestAltirraAssemblerProductionMachine },
		{ "Altirra_CS8900ALifecycle", ATTestAltirraCS8900ALifecycle },
		{ "Altirra_CS8900AProduct", ATTestAltirraCS8900AProduct },
		{ "Altirra_CS8900AResetRegisters", ATTestAltirraCS8900AResetRegisters },
		{ "Altirra_CS8900APageRegisters", ATTestAltirraCS8900APageRegisters },
		{ "Altirra_CS8900APointer", ATTestAltirraCS8900APointer },
		{ "Altirra_CS8900AAutoIncrement", ATTestAltirraCS8900AAutoIncrement },
		{ "Altirra_CS8900AUnicast", ATTestAltirraCS8900AUnicast },
		{ "Altirra_CS8900ABroadcast", ATTestAltirraCS8900ABroadcast },
		{ "Altirra_CS8900AFilter", ATTestAltirraCS8900AFilter },
		{ "Altirra_CS8900AReceiveQueue", ATTestAltirraCS8900AReceiveQueue },
		{ "Altirra_CS8900AReceiveSkip", ATTestAltirraCS8900AReceiveSkip },
		{ "Altirra_CS8900AReceiveEvent", ATTestAltirraCS8900AReceiveEvent },
		{ "Altirra_CS8900AReceiveOdd", ATTestAltirraCS8900AReceiveOdd },
		{ "Altirra_CS8900AReceivePadding", ATTestAltirraCS8900AReceivePadding },
		{ "Altirra_CS8900AReceiveBounds", ATTestAltirraCS8900AReceiveBounds },
		{ "Altirra_CS8900AQueueCapacity", ATTestAltirraCS8900AQueueCapacity },
		{ "Altirra_CS8900ATransmit", ATTestAltirraCS8900ATransmit },
		{ "Altirra_CS8900ATransmitBounds", ATTestAltirraCS8900ATransmitBounds },
		{ "Altirra_CS8900AResetTransfer", ATTestAltirraCS8900AResetTransfer },
		{ "Altirra_CS8900AEthernetBus", ATTestAltirraCS8900AEthernetBus },
		{ "Altirra_EthernetClockUnits", ATTestAltirraEthernetClockUnits },
		{ "Altirra_EthernetClockOrder", ATTestAltirraEthernetClockOrder },
		{ "Altirra_EthernetClockCancelRoot", ATTestAltirraEthernetClockCancelRoot },
		{ "Altirra_EthernetClockCancelInterior", ATTestAltirraEthernetClockCancelInterior },
		{ "Altirra_EthernetClockReuse", ATTestAltirraEthernetClockReuse },
		{ "Altirra_EthernetClockImmediate", ATTestAltirraEthernetClockImmediate },
		{ "Altirra_EthernetClockWrap", ATTestAltirraEthernetClockWrap },
		{ "Altirra_EthernetClockLongDeadline", ATTestAltirraEthernetClockLongDeadline },
		{ "Altirra_EthernetClockRearm", ATTestAltirraEthernetClockRearm },
		{ "Altirra_EthernetClockShutdown", ATTestAltirraEthernetClockShutdown },
		{ "Altirra_DragonCartSettingsDefaults", ATTestAltirraDragonCartSettingsDefaults },
		{ "Altirra_DragonCartSettingsRoundTrip", ATTestAltirraDragonCartSettingsRoundTrip },
		{ "Altirra_DragonCartSettingsPorts", ATTestAltirraDragonCartSettingsPorts },
		{ "Altirra_DragonCartMemoryMapping", ATTestAltirraDragonCartMemoryMapping },
		{ "Altirra_DragonCartDebugReads", ATTestAltirraDragonCartDebugReads },
		{ "Altirra_DragonCartColdReset", ATTestAltirraDragonCartColdReset },
		{ "Altirra_DragonCartShutdown", ATTestAltirraDragonCartShutdown },
		{ "Altirra_DragonCartDiagnosticsNone", ATTestAltirraDragonCartDiagnosticsNone },
		{ "Altirra_DragonCartDiagnosticsNAT", ATTestAltirraDragonCartDiagnosticsNAT },
		{ "Altirra_DragonCartPCapHeader", ATTestAltirraDragonCartPCapHeader },
		{ "Altirra_DragonCartPCapFrames", ATTestAltirraDragonCartPCapFrames },
		{ "Altirra_DragonCartPCapClose", ATTestAltirraDragonCartPCapClose },
		{ "Altirra_DragonCartPCapReset", ATTestAltirraDragonCartPCapReset },
		{ "Altirra_DragonCartPCapReopen", ATTestAltirraDragonCartPCapReopen },
		{ "Altirra_DragonCartPCapOpenError", ATTestAltirraDragonCartPCapOpenError },
		{ "Altirra_DragonCartGatewayARP", ATTestAltirraDragonCartGatewayARP },
		{ "Altirra_DragonCartVXLAN", ATTestAltirraDragonCartVXLAN },
		{ "Altirra_DragonCartNATUDP", ATTestAltirraDragonCartNATUDP },
		{ "Altirra_DragonCartDeviceFactory", ATTestAltirraDragonCartDeviceFactory },
		{ "Altirra_DragonCartDeviceReconfigure", ATTestAltirraDragonCartDeviceReconfigure },
		{ "Altirra_DragonCartSimulator", ATTestAltirraDragonCartSimulator },
		{ "Altirra_DebuggerHostValidation", ATTestAltirraDebuggerHostValidation },
		{ "Altirra_DebuggerBinding", ATTestAltirraDebuggerBinding },
		{ "Altirra_DebuggerMemoryCommands", ATTestAltirraDebuggerMemoryCommands },
		{ "Altirra_DebuggerFill", ATTestAltirraDebuggerFill },
		{ "Altirra_DebuggerRegisters", ATTestAltirraDebuggerRegisters },
		{ "Altirra_DebuggerSymbols", ATTestAltirraDebuggerSymbols },
		{ "Altirra_DebuggerAliases", ATTestAltirraDebuggerAliases },
		{ "Altirra_DebuggerQueue", ATTestAltirraDebuggerQueue },
		{ "Altirra_DebuggerAssembler", ATTestAltirraDebuggerAssembler },
		{ "Altirra_DebuggerPCBreakpoint", ATTestAltirraDebuggerPCBreakpoint },
		{ "Altirra_DebuggerCurrentPCSkip", ATTestAltirraDebuggerCurrentPCSkip },
		{ "Altirra_DebuggerConsoleHost", ATTestAltirraDebuggerConsoleHost },
		{ "Altirra_DebuggerSourceNavigation", ATTestAltirraDebuggerSourceNavigation },
		{ "Altirra_DebuggerSourceRejected", ATTestAltirraDebuggerSourceRejected },
		{ "Altirra_DebuggerOutputRouting", ATTestAltirraDebuggerOutputRouting },
		{ "Altirra_DebuggerNestedOutputRouting", ATTestAltirraDebuggerNestedOutputRouting },
		{ "Altirra_DebuggerBreakpointOutputRouting", ATTestAltirraDebuggerBreakpointOutputRouting },
		{ "Altirra_DebuggerThreadOutput", ATTestAltirraDebuggerThreadOutput },
		{ "Altirra_DebuggerTargetRemoval", ATTestAltirraDebuggerTargetRemoval },
		{ "Altirra_SDriveRead", ATTestAltirraSDriveRead },
		{ "Altirra_SDriveWrite", ATTestAltirraSDriveWrite },
		{ "Altirra_SDriveBounds", ATTestAltirraSDriveBounds },
		{ "Altirra_SDriveMissingAndReadOnly", ATTestAltirraSDriveMissingAndReadOnly },
		{ "Altirra_SDriveShortTransfers", ATTestAltirraSDriveShortTransfers },
		{ "Altirra_SDriveAddressing", ATTestAltirraSDriveAddressing },
		{ "Altirra_SDriveWireRead", ATTestAltirraSDriveWireRead },
		{ "Altirra_SDriveWireWrite", ATTestAltirraSDriveWireWrite },
		{ "Altirra_SDriveChecksumAbort", ATTestAltirraSDriveChecksumAbort },
		{ "Altirra_SDriveResetAndMedia", ATTestAltirraSDriveResetAndMedia },
		{ "Altirra_SDriveLifecycle", ATTestAltirraSDriveLifecycle },
		{ "Altirra_SDriveHighSpeed", ATTestAltirraSDriveHighSpeed },
		{ "Altirra_SIO2SDStatus", ATTestAltirraSIO2SDStatus },
		{ "Altirra_SIO2SDMappings", ATTestAltirraSIO2SDMappings },
		{ "Altirra_SIO2SDDirectory", ATTestAltirraSIO2SDDirectory },
		{ "Altirra_SIO2SDWrites", ATTestAltirraSIO2SDWrites },
		{ "Altirra_SIO2SDUnhandled", ATTestAltirraSIO2SDUnhandled },
		{ "Altirra_SIO2SDWire", ATTestAltirraSIO2SDWire },
		{ "Altirra_SIO2SDHighSpeed", ATTestAltirraSIO2SDHighSpeed },
		{ "Altirra_SIO2SDForcedHighSpeed", ATTestAltirraSIO2SDForcedHighSpeed },
		{ "Altirra_SIO2SDLifecycle", ATTestAltirraSIO2SDLifecycle },
		{ "Altirra_SDriveFullMachine", ATTestAltirraSDriveFullMachine },
		{ "Altirra_SIO2SDFullMachine", ATTestAltirraSIO2SDFullMachine },
		{ "Altirra_WarpOSBinding", ATTestAltirraWarpOSBinding },
		{ "Altirra_WarpOSMissingFirmware", ATTestAltirraWarpOSMissingFirmware },
		{ "Altirra_WarpOSFirmwareValidation", ATTestAltirraWarpOSFirmwareValidation },
		{ "Altirra_WarpOSNVRAM", ATTestAltirraWarpOSNVRAM },
		{ "Altirra_WarpOSMenuOverride", ATTestAltirraWarpOSMenuOverride },
		{ "Altirra_WarpOSWriteSelection", ATTestAltirraWarpOSWriteSelection },
		{ "Altirra_WarpOSKeepCurrent", ATTestAltirraWarpOSKeepCurrent },
		{ "Altirra_WarpOSReadback", ATTestAltirraWarpOSReadback },
		{ "Altirra_WarpOSInvalidCommands", ATTestAltirraWarpOSInvalidCommands },
		{ "Altirra_WarpOSGlitchAndReset", ATTestAltirraWarpOSGlitchAndReset },
		{ "Altirra_WarpOSReinitialize", ATTestAltirraWarpOSReinitialize },
		{ "Altirra_WarpOSCPUExecution", ATTestAltirraWarpOSCPUExecution },
		{ "Altirra_WarpOSFirmwareReload", ATTestAltirraWarpOSFirmwareReload },
		{ "Altirra_WarpOSFullMachine", ATTestAltirraWarpOSFullMachine },
		{ "Altirra_VeronicaInterfaces", ATTestVeronicaPortableInterfaces },
		{ "Altirra_VeronicaMappedRange", ATTestVeronicaPortableMappedRange },
		{ "Altirra_VeronicaColdReset", ATTestVeronicaPortableColdReset },
		{ "Altirra_VeronicaWindowBanking", ATTestVeronicaPortableWindowBanking },
		{ "Altirra_VeronicaCoProcessorExecution", ATTestVeronicaPortableCoProcessorExecution },
		{ "Altirra_VeronicaHistory", ATTestVeronicaPortableHistory },
		{ "Altirra_VeronicaShutdownReinitialize", ATTestVeronicaPortableShutdownReinitialize },
		{ "Altirra_VeronicaRegisterMirrors", ATTestVeronicaPortableRegisterMirrors },
		{ "Altirra_VeronicaAllMainBanksAndGating", ATTestVeronicaPortableAllMainBanksAndGating },
		{ "Altirra_VeronicaCoProcessorWindows", ATTestVeronicaPortableCoProcessorWindows },
		{ "Altirra_VeronicaMemoryBoundsAndHandlers", ATTestVeronicaPortableMemoryBoundsAndHandlers },
		{ "Altirra_VeronicaHistoryExecution", ATTestVeronicaPortableHistoryExecution },
		{ "Altirra_VeronicaBreakpoints", ATTestVeronicaPortableBreakpoints },
		{ "Altirra_VeronicaStepIntoOverOut", ATTestVeronicaPortableStepIntoOverOut },
		{ "Altirra_VeronicaStepOverCall", ATTestVeronicaPortableStepOverCall },
		{ "Altirra_VeronicaStepCancellation", ATTestVeronicaPortableStepCancellation },
		{ "Altirra_VeronicaFullMachine", ATTestVeronicaPortableFullMachine },
		{ "Altirra_VeronicaDebuggerSession", ATTestVeronicaPortableDebuggerSession },
		{ "Devices_BlockFilterInterfacesAndBacking", ATTestBlockFilterPortableInterfacesAndBacking },
		{ "Devices_BlockFilterOverlayAndReadThrough", ATTestBlockFilterPortableOverlayAndReadThrough },
		{ "Devices_BlockFilterMultiSectorGroups", ATTestBlockFilterPortableMultiSectorGroups },
		{ "Devices_BlockFilterSnapshotRestore", ATTestBlockFilterPortableSnapshotRestore },
		{ "Devices_BlockFilterSkipStorageSnapshot", ATTestBlockFilterPortableSkipStorageSnapshot },
		{ "Devices_BlockFilterClearAndReuse", ATTestBlockFilterPortableClearAndReuse },
		{ "Devices_BlockFilterRawImageBasePreserved", ATTestBlockFilterPortableRawImageBasePreserved },
		{ "Devices_BlockFilterSnapshotRejectsTruncatedSector", ATTestBlockFilterPortableSnapshotRejectsTruncatedSector },
		{ "Devices_SIOClockFactory", ATTestDevicesSIOClockFactory },
		{ "Devices_SIOClockAPETime", ATTestDevicesSIOClockAPETime },
		{ "Devices_SIOClockAspeQt", ATTestDevicesSIOClockAspeQt },
		{ "Devices_SIOClockSIO2USB", ATTestDevicesSIOClockSIO2USB },
		{ "Devices_SIOClockUnhandled", ATTestDevicesSIOClockUnhandled },
		{ "Devices_SIOClockAPETimeWire", ATTestDevicesSIOClockAPETimeWire },
		{ "Devices_SIOClockAspeQtWire", ATTestDevicesSIOClockAspeQtWire },
		{ "Devices_SIOClockSIO2USBWire", ATTestDevicesSIOClockSIO2USBWire },
		{ "Devices_SIOClockChecksumAndLifecycle", ATTestDevicesSIOClockChecksumAndLifecycle },
		{ "Devices_SIOClockFullMachine", ATTestDevicesSIOClockFullMachine },
		{ "Altirra_DongleFactorySettings", ATTestAltirraDongleFactorySettings },
		{ "Altirra_DongleMappingThroughRealPIA", ATTestAltirraDongleMappingThroughRealPIA },
		{ "Altirra_DonglePortSelection", ATTestAltirraDonglePortSelection },
		{ "Altirra_DongleRemovalDetachesPIAInput", ATTestAltirraDongleRemovalDetachesPIAInput },
		{ "Altirra_DongleSettingsUpdateRefreshesPort", ATTestAltirraDongleSettingsUpdateRefreshesPort },
		{ "Altirra_DongleLiveRebind", ATTestAltirraDongleLiveRebind },
		{ "Altirra_DongleFullMachine", ATTestAltirraDongleFullMachine },
		{ "Altirra_SerialLeavesDefinitionsAndIdleStatus", ATTestAltirraSerialLeavesDefinitionsAndIdleStatus },
		{ "Altirra_LoopbackDeferredLatestByte", ATTestAltirraLoopbackDeferredLatestByte },
		{ "Altirra_LoopbackFramingFlushAndShutdown", ATTestAltirraLoopbackFramingFlushAndShutdown },
		{ "Altirra_SerialSplitterRoutesAndDrains", ATTestAltirraSerialSplitterRoutesAndDrains },
		{ "Altirra_LoopbackFramingThresholds", ATTestAltirraLoopbackFramingThresholds },
		{ "Altirra_SerialLeavesFullMachine", ATTestAltirraSerialLeavesFullMachine },
		{ "Altirra_ParFileWriterBinaryAppendAndSettings", ATTestAltirraParFileWriterBinaryAppendAndSettings },
		{ "Altirra_ParFileWriterTextTranslation", ATTestAltirraParFileWriterTextTranslation },
		{ "Altirra_ParFileWriterSerialAndErrorRecovery", ATTestAltirraParFileWriterSerialAndErrorRecovery },
		{ "Altirra_ParallelToSerialUsesAttachedWriter", ATTestAltirraParallelToSerialUsesAttachedWriter },
		{ "Altirra_ParFileWriterTextSessionBoundaries", ATTestAltirraParFileWriterTextSessionBoundaries },
		{ "Altirra_ParFileWriterTextModeBoundaries", ATTestAltirraParFileWriterTextModeBoundaries },
		{ "Altirra_TestSIOPollDiscoveryAndHandlerBlocks", ATTestAltirraTestSIOPollDiscoveryAndHandlerBlocks },
		{ "Altirra_TestSIOPollResetAndType4", ATTestAltirraTestSIOPollResetAndType4 },
		{ "Altirra_TestSIOPollShutdownUnregisters", ATTestAltirraTestSIOPollShutdownUnregisters },
		{ "Altirra_TestSIOHighSpeedGetChecksum", ATTestAltirraTestSIOHighSpeedGetChecksum },
		{ "Altirra_TestSIOHighSpeedSectorWrapChecksum", ATTestAltirraTestSIOHighSpeedSectorWrapChecksum },
		{ "Altirra_TestSIOHighSpeedRejectsAndStops", ATTestAltirraTestSIOHighSpeedRejectsAndStops },
		{ "Altirra_TestSIOHighSpeedAbortStopsRawTransfer", ATTestAltirraTestSIOHighSpeedAbortStopsRawTransfer },
		{ "Altirra_TestSIOHighSpeedLongGet", ATTestAltirraTestSIOHighSpeedLongGet },
		{ "Altirra_TestSIOPollFullMachineHandler", ATTestAltirraTestSIOPollFullMachineHandler },
		{ "Altirra_CorvusParametersAndReset", ATTestAltirraCorvusParametersAndReset },
		{ "Altirra_CorvusReadWriteSectorAndBounds", ATTestAltirraCorvusReadWriteSectorAndBounds },
		{ "Altirra_CorvusReadOnlyFailureAndPrepFirmware", ATTestAltirraCorvusReadOnlyFailureAndPrepFirmware },
		{ "Altirra_CorvusActualPIAAndBus", ATTestAltirraCorvusActualPIAAndBus },
		{ "Altirra_CorvusNoMediaAndCommandTimeout", ATTestAltirraCorvusNoMediaAndCommandTimeout },
		{ "Altirra_CorvusPrepFirmwareWriteAndVerify", ATTestAltirraCorvusPrepFirmwareWriteAndVerify },
		{ "Altirra_CorvusAltPortInitialClock", ATTestAltirraCorvusAltPortInitialClock },
		{ "Altirra_CorvusFullMachinePIA", ATTestAltirraCorvusFullMachinePIA },
		{ "Altirra_ExeLoaderFirmwareAndStatus", ATTestAltirraExeLoaderFirmwareAndStatus },
		{ "Altirra_ExeLoaderSegmentSequenceAndRunAddress", ATTestAltirraExeLoaderSegmentSequenceAndRunAddress },
		{ "Altirra_ExeLoaderChunkingAndNoBasicPreload", ATTestAltirraExeLoaderChunkingAndNoBasicPreload },
		{ "Altirra_ExeLoaderMalformedAndShutdown", ATTestAltirraExeLoaderMalformedAndShutdown },
		{ "Altirra_ExeLoaderExplicitRunAddressAndEOF", ATTestAltirraExeLoaderExplicitRunAddressAndEOF },
		{ "Altirra_ExeLoaderBootsXEXWithoutRUNAD", ATTestAltirraExeLoaderBootsXEXWithoutRUNAD },
		{ "Altirra_ExeLoaderNoBasicInitExecution", ATTestAltirraExeLoaderNoBasicInitExecution },
		{ "Devices_NetSerialSettingsAndPortBounds", ATTestDevicesNetSerialSettingsAndPortBounds },
		{ "Altirra_PipeSerialFactorySettings", ATTestAltirraPipeSerialFactorySettings },
		{ "Altirra_DeviceCatalogDefinitions", ATTestAltirraDeviceCatalogDefinitions },
		{ "Altirra_DeviceCatalogDescriptions", ATTestAltirraDeviceCatalogDescriptions },
		{ "Altirra_DeviceCatalogRegistration", ATTestAltirraDeviceCatalogRegistration },
		{ "Altirra_DeviceConfigurationAddUpdateRemove", ATTestAltirraDeviceConfigurationAddUpdateRemove },
		{ "Altirra_DeviceConfigurationExportImportRoundTrip", ATTestAltirraDeviceConfigurationExportImportRoundTrip },
		{ "Altirra_DeviceConfigurationRejectsBeforeReplace", ATTestAltirraDeviceConfigurationRejectsBeforeReplace },
		{ "Altirra_DeviceConfigurationPreservesProtectedDevices", ATTestAltirraDeviceConfigurationPreservesProtectedDevices },
		{ "Altirra_DeviceConfigurationAppendRollbackPreservesExistingTree", ATTestAltirraDeviceConfigurationAppendRollbackPreservesExistingTree },
		{ "Altirra_GenericConfigPortablePipeSerial", ATTestAltirraGenericConfigPortablePipeSerial },
		{ "Altirra_GenericConfigPortableMultiplexer", ATTestAltirraGenericConfigPortableMultiplexer },
		{ "Altirra_GenericConfigPortablePrinter", ATTestAltirraGenericConfigPortablePrinter },
		{ "Altirra_GenericConfigPortableBlackBoxFloppy", ATTestAltirraGenericConfigPortableBlackBoxFloppy },
		{ "Altirra_GenericConfigPortable1020", ATTestAltirraGenericConfigPortable1020 },
		{ "Altirra_GenericConfigPortableVideoStillImage", ATTestAltirraGenericConfigPortableVideoStillImage },
		{ "Altirra_ConfigValidationDecimalAndBounds", ATTestAltirraConfigValidationDecimalAndBounds },
		{ "Altirra_ConfigValidationRejectsInvalidFields", ATTestAltirraConfigValidationRejectsInvalidFields },
		{ "Altirra_ConfigValidationRequiredText", ATTestAltirraConfigValidationRequiredText },
		{ "Altirra_ComputerEyesConfigPortable", ATTestAltirraComputerEyesConfigPortable },
		{ "Altirra_ParFileWriterConfigPortable", ATTestAltirraParFileWriterConfigPortable },
		{ "Altirra_DeviceOptionsCorvus", ATTestAltirraDeviceOptionsCorvus },
		{ "Altirra_DeviceOptionsXEP80", ATTestAltirraDeviceOptionsXEP80 },
		{ "Altirra_DeviceOptions815", ATTestAltirraDeviceOptions815 },
		{ "Altirra_DeviceOptionsSIDE3", ATTestAltirraDeviceOptionsSIDE3 },
		{ "Altirra_DeviceOptionsVBXE", ATTestAltirraDeviceOptionsVBXE },
		{ "Altirra_GenericIntDropWriteMapping", ATTestAltirraGenericIntDropWriteMapping },
		{ "Altirra_GenericSliderPropertyMapping", ATTestAltirraGenericSliderPropertyMapping },
		{ "Altirra_GenericSliderDisplayOptions", ATTestAltirraGenericSliderDisplayOptions },
		{ "Altirra_Happy810ConfigDefaultsAndRate", ATTestAltirraHappy810ConfigDefaultsAndRate },
		{ "Altirra_Happy810ConfigNormalization", ATTestAltirraHappy810ConfigNormalization },
		{ "Altirra_GenericStringValidation", ATTestAltirraGenericStringValidation },
		{ "Altirra_GenericStringValidationNormalization", ATTestAltirraGenericStringValidationNormalization },
		{ "Altirra_DongleConfigDefaultsAndNormalization", ATTestAltirraDongleConfigDefaultsAndNormalization },
		{ "Altirra_DongleConfigInvalidMappings", ATTestAltirraDongleConfigInvalidMappings },
		{ "Altirra_DongleConfigPropertyTypes", ATTestAltirraDongleConfigPropertyTypes },
		{ "Altirra_VeronicaConfigDefaultsAndVersion", ATTestAltirraVeronicaConfigDefaultsAndVersion },
		{ "Altirra_VeronicaConfigLegacyValues", ATTestAltirraVeronicaConfigLegacyValues },
		{ "Altirra_BlackBoxConfigDefaultsAndSwitches", ATTestAltirraBlackBoxConfigDefaultsAndSwitches },
		{ "Altirra_BlackBoxConfigSizesAndNormalization", ATTestAltirraBlackBoxConfigSizesAndNormalization },
		{ "Altirra_GenericIntPropertyMapping", ATTestAltirraGenericIntPropertyMapping },
		{ "Altirra_GenericIntMappingValidation", ATTestAltirraGenericIntMappingValidation },
		{ "Altirra_GenericStringDropDownChoices", ATTestAltirraGenericStringDropDownChoices },
		{ "Altirra_GenericStringDropDownCustomText", ATTestAltirraGenericStringDropDownCustomText },
		{ "Altirra_ModemDefaultsAndBindings", ATTestAltirraModemDefaultsAndBindings },
		{ "Altirra_ModemCustomAndNetworkModes", ATTestAltirraModemCustomAndNetworkModes },
		{ "Altirra_ModemPortAndRateNormalization", ATTestAltirraModemPortAndRateNormalization },
		{ "Altirra_1030VariantsAndTypedEmulation", ATTestAltirra1030VariantsAndTypedEmulation },
		{ "Altirra_1400XLAndPocketModemOptions", ATTestAltirra1400XLAndPocketModemOptions },
		{ "Altirra_SX212TypedRatesAndEmulation", ATTestAltirraSX212TypedRatesAndEmulation },
		{ "Altirra_MyIDE2ConfigVersions", ATTestAltirraMyIDE2ConfigVersions },
		{ "Altirra_DiskDriveFullConfigIds", ATTestAltirraDiskDriveFullConfigIds },
		{ "Altirra_KMKJZIDEConfig", ATTestAltirraKMKJZIDEConfig },
		{ "Altirra_CovoxConfig", ATTestAltirraCovoxConfig },
		{ "Altirra_KMKJZIDE2ConfigDefaultsAndBindings", ATTestAltirraKMKJZIDE2ConfigDefaultsAndBindings },
		{ "Altirra_KMKJZIDE2ConfigNormalization", ATTestAltirraKMKJZIDE2ConfigNormalization },
		{ "Altirra_ATR8000ConfigDefaultsAndDrives", ATTestAltirraATR8000ConfigDefaultsAndDrives },
		{ "Altirra_ATR8000ConfigSignalBindings", ATTestAltirraATR8000ConfigSignalBindings },
		{ "Altirra_PercomRFDConfig", ATTestAltirraPercomRFDConfig },
		{ "Altirra_PercomATConfig", ATTestAltirraPercomATConfig },
		{ "Altirra_PercomATSPDConfig", ATTestAltirraPercomATSPDConfig },
		{ "Altirra_GenericBoolPropertyMapping", ATTestAltirraGenericBoolPropertyMapping },
		{ "Altirra_GenericDirectoryPathBinding", ATTestAltirraGenericDirectoryPathBinding },
		{ "Altirra_AMDCConfigDefaultsAndSwitches", ATTestAltirraAMDCConfigDefaultsAndSwitches },
		{ "Altirra_AMDCConfigBindingsAndNormalization", ATTestAltirraAMDCConfigBindingsAndNormalization },
		{ "Altirra_VirtFATConfigDirectoryAndRequiredPath", ATTestAltirraVirtFATConfigDirectoryAndRequiredPath },
		{ "Altirra_QuickStateEmptyAndClear", ATTestAltirraQuickStateEmptyAndClear },
		{ "Altirra_QuickStateRestoreAndBasic", ATTestAltirraQuickStateRestoreAndBasic },
		{ "Altirra_QuickStateReplaceRepeatAndIsolation", ATTestAltirraQuickStateReplaceRepeatAndIsolation },
		{ "Altirra_QuickStateSaveFailurePreservesSlot", ATTestAltirraQuickStateSaveFailurePreservesSlot },
		{ "Altirra_QuickStatePreservesPauseState", ATTestAltirraQuickStatePreservesPauseState },
		{ "Altirra_MouseInputGeometry", ATTestAltirraMouseInputGeometry },
		{ "Altirra_MouseInputCaptureAndActiveMap", ATTestAltirraMouseInputCaptureAndActiveMap },
		{ "Altirra_MouseInputAbsoluteButtonsAndRelease", ATTestAltirraMouseInputAbsoluteButtonsAndRelease },
		{ "Altirra_MouseInputRelativeAndAlt", ATTestAltirraMouseInputRelativeAndAlt },
		{ "Altirra_MouseInputWheelFractions", ATTestAltirraMouseInputWheelFractions },
		{ "Altirra_JoystickManagerAnalogSurvivesUnplug", ATTestAltirraJoystickManagerAnalogSurvivesUnplug },
		{ "Altirra_JoystickTransformDefaultsAndStick", ATTestAltirraJoystickTransformDefaultsAndStick },
		{ "Altirra_JoystickTransformTriggers", ATTestAltirraJoystickTransformTriggers },
		{ "Altirra_JoystickTransformDirections", ATTestAltirraJoystickTransformDirections },
		{ "Altirra_JoystickManagerInitAndStableSlots", ATTestAltirraJoystickManagerInitAndStableSlots },
		{ "Altirra_JoystickManagerRouteAndUnplug", ATTestAltirraJoystickManagerRouteAndUnplug },
		{ "Altirra_JoystickManagerPreservesOtherInputs", ATTestAltirraJoystickManagerPreservesOtherInputs },
		{ "Altirra_JoystickManagerTransformsAndActivity", ATTestAltirraJoystickManagerTransformsAndActivity },
		{ "Altirra_JoystickManagerCaptureAndTransientPoll", ATTestAltirraJoystickManagerCaptureAndTransientPoll },
		{ "Altirra_JoystickManagerCaptureAxisAndPOV", ATTestAltirraJoystickManagerCaptureAxisAndPOV },
		{ "Altirra_JoystickManagerLifecycle", ATTestAltirraJoystickManagerLifecycle },
		{ "Altirra_NetSerialConfigPortableDefaultsAndLimits", ATTestAltirraNetSerialConfigPortableDefaultsAndLimits },
		{ "Altirra_NetSerialConfigPortableReadAndEdit", ATTestAltirraNetSerialConfigPortableReadAndEdit },
		{ "Altirra_NetSerialConfigPortableBoundaryValues", ATTestAltirraNetSerialConfigPortableBoundaryValues },
		{ "Altirra_AdapterConfig850", ATTestAltirraAdapterConfig850 },
		{ "Altirra_AdapterConfig850FullBaudChoices", ATTestAltirraAdapterConfig850FullBaudChoices },
		{ "Altirra_AdapterConfigSoundBoard", ATTestAltirraAdapterConfigSoundBoard },
		{ "Altirra_PipeSerialNameErrors", ATTestAltirraPipeSerialNameErrors },
		{ "Altirra_PipeSerialRXTXAndFraming", ATTestAltirraPipeSerialRXTXAndFraming },
		{ "Altirra_PipeSerialRingWrapAndReadReady", ATTestAltirraPipeSerialRingWrapAndReadReady },
		{ "Altirra_PipeSerialFlushAndColdReset", ATTestAltirraPipeSerialFlushAndColdReset },
		{ "Altirra_PipeSerialDisconnectReconnectAndRename", ATTestAltirraPipeSerialDisconnectReconnectAndRename },
		{ "Altirra_PipeSerialCallbackRemoval", ATTestAltirraPipeSerialCallbackRemoval },
		{ "Altirra_PipeSerialRemoveWithPendingCallback", ATTestAltirraPipeSerialRemoveWithPendingCallback },
		{ "Altirra_PipeSerialRemoveFromReadReady", ATTestAltirraPipeSerialRemoveFromReadReady },
		{ "Altirra_PipeSerialFullRXBuffer", ATTestAltirraPipeSerialFullRXBuffer },
		{ "Altirra_PipeSerialRVerterSIOBridge", ATTestAltirraPipeSerialRVerterSIOBridge },
		{ "Altirra_CustomNetworkRestore", ATTestAltirraCustomNetworkRestore },
		{ "Altirra_CustomVMSegmentEndian", ATTestAltirraCustomVMSegmentEndian },
		{ "Altirra_PNGDecoderHeader", ATTestAltirraPNGDecoderHeader },
		{ "Altirra_PNGDecoderRGBPixels", ATTestAltirraPNGDecoderRGBPixels },
		{ "Altirra_PNGDecoderInputErrors", ATTestAltirraPNGDecoderInputErrors },
		{ "ATVM_CompilerArithmetic", ATTestATVMCompilerArithmetic },
		{ "ATVM_CompilerControlFlow", ATTestATVMCompilerControlFlow },
		{ "ATVM_CompilerExternalMethodDomainParameter", ATTestATVMCompilerExternalMethodDomainParameter },
		{ "IO_AudioReaderDetectWAV", ATTestIOAudioReaderDetectWAV },
		{ "IO_AudioReaderDetectUnsupported", ATTestIOAudioReaderDetectUnsupported },
		{ "Altirra_CustomVMSegmentRanges", ATTestAltirraCustomVMSegmentRanges },
		{ "Altirra_CustomVMSegmentBulkOps", ATTestAltirraCustomVMSegmentBulkOps },
		{ "Altirra_CustomVMSegmentTranslate", ATTestAltirraCustomVMSegmentTranslate },
		{ "Altirra_CustomVMSegmentReadOnly", ATTestAltirraCustomVMSegmentReadOnly },
		{ "Altirra_CustomVMImagePixelsAndClipping", ATTestAltirraCustomVMImagePixelsAndClipping },
		{ "Altirra_CustomVMImageBlt", ATTestAltirraCustomVMImageBlt },
		{ "Altirra_CustomVMImageExpand1", ATTestAltirraCustomVMImageExpand1 },
		{ "Altirra_CustomVMSoundParams", ATTestAltirraCustomVMSoundParams },
		{ "Altirra_CustomDeviceFactoryAndSettings", ATTestAltirraCustomDeviceFactoryAndSettings },
		{ "Altirra_CustomDeviceSegmentMemoryMapping", ATTestAltirraCustomDeviceSegmentMemoryMapping },
		{ "Altirra_CustomDeviceLifecycleEvents", ATTestAltirraCustomDeviceLifecycleEvents },
		{ "Altirra_CustomDeviceFourByteInitialPattern", ATTestAltirraCustomDeviceFourByteInitialPattern },
		{ "Altirra_CustomDeviceInvalidConfigRepairAndDetach", ATTestAltirraCustomDeviceInvalidConfigRepairAndDetach },
		{ "Altirra_CustomDeviceConsoleTargetsMachine", ATTestAltirraCustomDeviceConsoleTargetsMachine },
		{ "Altirra_CustomDeviceDeferredUICommand", ATTestAltirraCustomDeviceDeferredUICommand },
		{ "Altirra_CustomDeviceCancelQueuedUICommand", ATTestAltirraCustomDeviceCancelQueuedUICommand },
		{ "Altirra_CustomDeviceIndependentUICommands", ATTestAltirraCustomDeviceIndependentUICommands },
		{ "Altirra_CustomDeviceDuplicateUICommands", ATTestAltirraCustomDeviceDuplicateUICommands },
		{ "Altirra_CustomDeviceCancelOneUICommand", ATTestAltirraCustomDeviceCancelOneUICommand },
		{ "Altirra_CustomDeviceRestartUICommandThread", ATTestAltirraCustomDeviceRestartUICommandThread },
		{ "Altirra_CustomHardwareScriptedRegisters", ATTestAltirraCustomHardwareScriptedRegisters },
		{ "Altirra_CustomHardwareVBlankCallback", ATTestAltirraCustomHardwareVBlankCallback },
		{ "Altirra_CustomNetworkPartialTransfers", ATTestAltirraCustomNetworkPartialTransfers },
		{ "Altirra_CustomNetworkNotifications", ATTestAltirraCustomNetworkNotifications },
		{ "Altirra_CustomNetworkReconnect", ATTestAltirraCustomNetworkReconnect },
		{ "Altirra_CustomNetworkFailedCreation", ATTestAltirraCustomNetworkFailedCreation },
		{ "Altirra_CustomNetworkFailedConnection", ATTestAltirraCustomNetworkFailedConnection },
		{ "Altirra_CustomNetworkShutdown", ATTestAltirraCustomNetworkShutdown },
		{ "Altirra_CustomNetworkShutdownWaiters", ATTestAltirraCustomNetworkShutdownWaiters },
		{ "Altirra_CustomNetworkShutdownFromNotification", ATTestAltirraCustomNetworkShutdownFromNotification },
		{ "Altirra_CustomNetworkNativeTransfer", ATTestAltirraCustomNetworkNativeTransfer },
		{ "Altirra_CustomNetworkNativeReconnect", ATTestAltirraCustomNetworkNativeReconnect },
		{ "Devices_NetSerialLoopbackTransferAndFraming", ATTestDevicesNetSerialLoopbackTransferAndFraming },
		{ "Devices_NetSerialConnectModeBidirectionalAndBaudZero", ATTestDevicesNetSerialConnectModeBidirectionalAndBaudZero },
		{ "Devices_NetSerialFlushResetAndShutdownCallbacks", ATTestDevicesNetSerialFlushResetAndShutdownCallbacks },
		{ "Devices_NetSerialRemovalWithPendingSocketClose", ATTestDevicesNetSerialRemovalWithPendingSocketClose },
		{ "Altirra_VideoGeneratorFrameContract", ATTestAltirraVideoGeneratorFrameContract },
		{ "Altirra_ComputerEyesBrightnessSettings", ATTestAltirraComputerEyesBrightnessSettings },
		{ "Altirra_ComputerEyesInitialPIAOutputState", ATTestAltirraComputerEyesInitialPIAOutputState },
		{ "Altirra_ComputerEyesTimedAcquisitionAndLiveBrightness", ATTestAltirraComputerEyesTimedAcquisitionAndLiveBrightness },
		{ "Altirra_ComputerEyesDetachShutdownAndReinit", ATTestAltirraComputerEyesDetachShutdownAndReinit },
		{ "Altirra_ComputerEyesExactTimingAndReset", ATTestAltirraComputerEyesExactTimingAndReset },
		{ "Altirra_ComputerEyesFullMachine6502", ATTestAltirraComputerEyesFullMachine6502 },
		{ "Altirra_SuperSALTFactoryAndLifecycle", ATTestAltirraSuperSALTFactoryAndLifecycle },
		{ "Altirra_SuperSALTGPIOBusMux", ATTestAltirraSuperSALTGPIOBusMux },
		{ "Altirra_SuperSALTADCVoltages", ATTestAltirraSuperSALTADCVoltages },
		{ "Altirra_SuperSALTPotsAndMotor", ATTestAltirraSuperSALTPotsAndMotor },
		{ "Altirra_SuperSALTControlLinesAndRemoval", ATTestAltirraSuperSALTControlLinesAndRemoval },
		{ "Altirra_SuperSALTSerialGenerator", ATTestAltirraSuperSALTSerialGenerator },
		{ "Altirra_SuperSALTSerialLoopback", ATTestAltirraSuperSALTSerialLoopback },
		{ "Altirra_SuperSALTAudioMixing", ATTestAltirraSuperSALTAudioMixing },
		{ "Altirra_SuperSALTReinitClockNotification", ATTestAltirraSuperSALTReinitClockNotification },
		{ "Altirra_SuperSALTFullMachine6502", ATTestAltirraSuperSALTFullMachine6502 },
		{ "Library_DiskDriveFactoryAndSettings", ATTestLibraryDiskDriveFactoryAndSettings },
		{ "Library_DiskDriveReadAndWrite", ATTestLibraryDiskDriveReadAndWrite },
		{ "Library_DiskDriveReadOnlyAndBounds", ATTestLibraryDiskDriveReadOnlyAndBounds },
		{ "Library_DiskDriveWritePERCOMRoundTrip", ATTestLibraryDiskDriveWritePERCOMRoundTrip },
		{ "Library_DiskDriveEmptyPathUnmount", ATTestLibraryDiskDriveEmptyPathUnmount },
		{ "Library_DiskDriveDefaultEmptyImage", ATTestLibraryDiskDriveDefaultEmptyImage },
		{ "Library_DiskDriveEmptyWritableSettings", ATTestLibraryDiskDriveEmptyWritableSettings },
		{ "Library_DiskDriveAcceleratedShortWrite", ATTestLibraryDiskDriveAcceleratedShortWrite },
		{ "Library_DiskDriveFullOSSIORoundTrip", ATTestLibraryDiskDriveFullOSSIORoundTrip },
		{ "Library_DiskDriveSectorSizesAndWriteVerify", ATTestLibraryDiskDriveSectorSizesAndWriteVerify },
		{ "Library_DiskDriveShortPERCOMPreservesState", ATTestLibraryDiskDriveShortPERCOMPreservesState },
		{ "Library_DiskDriveBadChecksumDoesNotWrite", ATTestLibraryDiskDriveBadChecksumDoesNotWrite },
		{ "Library_DiskDriveMediaChangeDuringWrite", ATTestLibraryDiskDriveMediaChangeDuringWrite },
		{ "Library_VFATFactoryGeometryAndBPB", ATTestLibraryVFATFactoryGeometryAndBPB },
		{ "Library_VFATDirectoryFATAndFileData", ATTestLibraryVFATDirectoryFATAndFileData },
		{ "Library_VFATMirrorsBackupAndSerial", ATTestLibraryVFATMirrorsBackupAndSerial },
		{ "Library_VFATFreeClusterAccounting", ATTestLibraryVFATFreeClusterAccounting },
		{ "Library_VFATEmptyAndZeroLength", ATTestLibraryVFATEmptyAndZeroLength },
		{ "Library_VFATUnrepresentableFileSize", ATTestLibraryVFATUnrepresentableFileSize },
		{ "Library_VFATZeroLengthInterleaving", ATTestLibraryVFATZeroLengthInterleaving },
		{ "Library_VFATMultiClusterAndLargeRoot", ATTestLibraryVFATMultiClusterAndLargeRoot },
		{ "Library_VFATRootCapacity", ATTestLibraryVFATRootCapacity },
		{ "Library_VFATLongNamesUnicode", ATTestLibraryVFATLongNamesUnicode },
		{ "Library_VFATReadOnlyAndBounds", ATTestLibraryVFATReadOnlyAndBounds },
		{ "Library_VFATDynamicRescanAndLifecycle", ATTestLibraryVFATDynamicRescanAndLifecycle },
		{ "Devices_MultiplexerSettings", ATTestDevicesMultiplexerSettings },
		{ "Devices_MultiplexerRealCCTLVIA", ATTestDevicesMultiplexerRealCCTLVIA },
		{ "Devices_MultiplexerFullMachine6502", ATTestDevicesMultiplexerFullMachine6502 },
		{ "Devices_MultiplexerHostRejectsInvalidSIODeviceId", ATTestDevicesMultiplexerHostRejectsInvalidSIODeviceId },
		{ "Devices_MultiplexerRemoveWithPendingSocketCallbacks", ATTestDevicesMultiplexerRemoveWithPendingSocketCallbacks },
		{ "Altirra_XEP80FactoryAndSettings", ATTestAltirraXEP80FactoryAndSettings },
		{ "Altirra_XEP80VideoOutputResetContract", ATTestAltirraXEP80VideoOutputResetContract },
		{ "Altirra_XEP80PIATextAndReset", ATTestAltirraXEP80PIATextAndReset },
		{ "Altirra_XEP80PortFourRouting", ATTestAltirraXEP80PortFourRouting },
		{ "Altirra_SerialSplitterDetachFlushAndSettings", ATTestAltirraSerialSplitterDetachFlushAndSettings },
		{ "Altirra_DebuggerAccessBreakpoint", ATTestAltirraDebuggerAccessBreakpoint },
		{ "Altirra_DebuggerConditionalBreakpoint", ATTestAltirraDebuggerConditionalBreakpoint },
		{ "Altirra_DebuggerOneShot", ATTestAltirraDebuggerOneShot },
		{ "Altirra_DebuggerStepInto", ATTestAltirraDebuggerStepInto },
		{ "Altirra_DebuggerStepOver", ATTestAltirraDebuggerStepOver },
		{ "Altirra_DebuggerStepOut", ATTestAltirraDebuggerStepOut },
		{ "Altirra_DebuggerRunCycles", ATTestAltirraDebuggerRunCycles },
		{ "Altirra_DebuggerInvalidInput", ATTestAltirraDebuggerInvalidInput },
		{ "Altirra_DebuggerCancellation", ATTestAltirraDebuggerCancellation },
		{ "Altirra_DebuggerTwoMachines", ATTestAltirraDebuggerTwoMachines },
		{ "Altirra_DebuggerReturnedContext", ATTestAltirraDebuggerReturnedContext },
		{ "Altirra_DebuggerNestedSessions", ATTestAltirraDebuggerNestedSessions },
		{ "Altirra_DebuggerReleaseDuringOutput", ATTestAltirraDebuggerReleaseDuringOutput },
		{ "Altirra_DebuggerDeferredDetach", ATTestAltirraDebuggerDeferredDetach },
		{ "Altirra_DebuggerDestructorUnregister", ATTestAltirraDebuggerDestructorUnregister },
		{ "Altirra_DebuggerClients", ATTestAltirraDebuggerClients },
		{ "Altirra_ExpressionInversion", ATTestAltirraExpressionInversion },
		{ "Altirra_ExpressionExtractConditions", ATTestAltirraExpressionExtractConditions },
		{ "Altirra_ExpressionProductionCPU", ATTestAltirraExpressionProductionCPU },
		{ "Altirra_ExpressionProductionMachine", ATTestAltirraExpressionProductionMachine },
		{ "Altirra_UIHeldInputFormatting", ATTestAltirraUIHeldInputFormatting },
		{ "Altirra_UICounterFormatting", ATTestAltirraUICounterFormatting },
		{ "Altirra_PaletteConfigHandlers", ATTestAltirraPaletteConfigHandlers },
		{ "Altirra_PaletteConfigLive", ATTestAltirraPaletteConfigLive },
		{ "Altirra_SimulatorConstruction", ATTestAltirraSimulatorConstruction },
		{ "Altirra_SimulatorBootPAL", ATTestAltirraSimulatorBootPAL },
		{ "Altirra_SimulatorKeyboardBASIC", ATTestAltirraSimulatorKeyboardBASIC },
		{ "Altirra_SimulatorPauseResume", ATTestAltirraSimulatorPauseResume },
		{ "Altirra_SimulatorPowerOnDelay", ATTestAltirraSimulatorPowerOnDelay },
		{ "Altirra_SimulatorROMMapping", ATTestAltirraSimulatorROMMapping },
		{ "Altirra_SimulatorSnapshot", ATTestAltirraSimulatorSnapshot },
		{ "Altirra_SimulatorDiskOwner", ATTestAltirraSimulatorDiskOwner },
		{ "Altirra_SimulatorProgramLoad", ATTestAltirraSimulatorProgramLoad },
		{ "Altirra_SimulatorProgramConflict", ATTestAltirraSimulatorProgramConflict },
		{ "Altirra_SimulatorTracing", ATTestAltirraSimulatorTracing },
		{ "Altirra_SimulatorVerifier", ATTestAltirraSimulatorVerifier },
		{ "Altirra_SimulatorAudioMonitors", ATTestAltirraSimulatorAudioMonitors },
		{ "Altirra_SimulatorRewind", ATTestAltirraSimulatorRewind },
		{ "Altirra_SimulatorHostValidation", ATTestAltirraSimulatorHostValidation },
		{ "Altirra_SimulatorServices", ATTestAltirraSimulatorServices },
		{ "Altirra_SimulatorBootXL", ATTestAltirraSimulatorBootXL },
		{ "Altirra_UIAudioStatusInvalidRate", ATTestAltirraUIAudioStatusInvalidRate },
		{ "Altirra_UIAudioPokeyDividers", ATTestAltirraUIAudioPokeyDividers },
		{ "Altirra_UIAudioPokeyClocks", ATTestAltirraUIAudioPokeyClocks },
		{ "Altirra_UIAudioPokeyModes", ATTestAltirraUIAudioPokeyModes },
		{ "Altirra_UIAudioPokeyMasks", ATTestAltirraUIAudioPokeyMasks },
		{ "Altirra_UIAudioPokeyWaveformBounds", ATTestAltirraUIAudioPokeyWaveformBounds },
		{ "Altirra_UIAudioPokeyWaveformOrder", ATTestAltirraUIAudioPokeyWaveformOrder },
		{ "Altirra_UIAudioPokeyPoints", ATTestAltirraUIAudioPokeyPoints },
		{ "Altirra_UIAudioPokeyActual", ATTestAltirraUIAudioPokeyActual },
		{ "Altirra_UIAudioPokeyDetached", ATTestAltirraUIAudioPokeyDetached },
		{ "Altirra_UIAudioSIDRegisters", ATTestAltirraUIAudioSIDRegisters },
		{ "Altirra_UIAudioSIDEnvelopes", ATTestAltirraUIAudioSIDEnvelopes },
		{ "Altirra_UIAudioSIDActual", ATTestAltirraUIAudioSIDActual },
		{ "Altirra_UIAudioScopeRates", ATTestAltirraUIAudioScopeRates },
		{ "Altirra_UIAudioScopeLifecycle", ATTestAltirraUIAudioScopeLifecycle },
		{ "Altirra_UIAudioScopeActual", ATTestAltirraUIAudioScopeActual },
		{ "Altirra_UIAudioScopeStereoWait", ATTestAltirraUIAudioScopeStereoWait },
		{ "Altirra_UIAudioScopeDownsample", ATTestAltirraUIAudioScopeDownsample },
		{ "Altirra_UIAudioScopeWidths", ATTestAltirraUIAudioScopeWidths },
		{ "Altirra_UIAudioScopeSharedMonitor", ATTestAltirraUIAudioScopeSharedMonitor },
		{ "Altirra_UIAudioScopeRebind", ATTestAltirraUIAudioScopeRebind },
		{ "Altirra_UIAudioScopeRateChange", ATTestAltirraUIAudioScopeRateChange },
		{ "Altirra_UIAudioScopeDetached", ATTestAltirraUIAudioScopeDetached },
		{ "Altirra_UIAudioScopeInvalidBuffer", ATTestAltirraUIAudioScopeInvalidBuffer },
		{ "Altirra_UIAudioScopePoints", ATTestAltirraUIAudioScopePoints },
		{ "Altirra_UIAudioScopePublisher", ATTestAltirraUIAudioScopePublisher },
		{ "Altirra_UIStatusDiskColors", ATTestAltirraUIStatusDiskColors },
		{ "Altirra_UIStatusFlagHolds", ATTestAltirraUIStatusFlagHolds },
		{ "Altirra_UIStatusPulse", ATTestAltirraUIStatusPulse },
		{ "Altirra_UIStatusHoldCancellation", ATTestAltirraUIStatusHoldCancellation },
		{ "Altirra_UIStatusInvalidIndices", ATTestAltirraUIStatusInvalidIndices },
		{ "Altirra_UIStatusDiskErrors", ATTestAltirraUIStatusDiskErrors },
		{ "Altirra_UIStatusDiskSegments", ATTestAltirraUIStatusDiskSegments },
		{ "Altirra_UIStatusHostActivity", ATTestAltirraUIStatusHostActivity },
		{ "Altirra_UIStatusPCLink", ATTestAltirraUIStatusPCLink },
		{ "Altirra_UIStatusIDE", ATTestAltirraUIStatusIDE },
		{ "Altirra_UIStatusFlashAndCartridge", ATTestAltirraUIStatusFlashAndCartridge },
		{ "Altirra_UIStatusCassetteFormatting", ATTestAltirraUIStatusCassetteFormatting },
		{ "Altirra_UIStatusCassetteTail", ATTestAltirraUIStatusCassetteTail },
		{ "Altirra_UIStatusRecording", ATTestAltirraUIStatusRecording },
		{ "Altirra_UIStatusRecordingPause", ATTestAltirraUIStatusRecordingPause },
		{ "Altirra_UIStatusNumericLimits", ATTestAltirraUIStatusNumericLimits },
		{ "Altirra_UIStatusMessagePriority", ATTestAltirraUIStatusMessagePriority },
		{ "Altirra_UIStatusMessageExpiry", ATTestAltirraUIStatusMessageExpiry },
		{ "Altirra_UIStatusErrorSources", ATTestAltirraUIStatusErrorSources },
		{ "Altirra_UIStatusErrorCapacity", ATTestAltirraUIStatusErrorCapacity },
		{ "Altirra_UIStatusClockWrap", ATTestAltirraUIStatusClockWrap },
		{ "Altirra_UIStatusPollDoesNotAdvance", ATTestAltirraUIStatusPollDoesNotAdvance },
		{ "Altirra_UIStatusDiskInterface", ATTestAltirraUIStatusDiskInterface },
		{ "Altirra_SettingsMachineHardwareWriteFormat", ATTestAltirraSettingsMachineHardwareWriteFormat },
		{ "Altirra_SettingsMachineHardwareRoundTrip", ATTestAltirraSettingsMachineHardwareRoundTrip },
		{ "Altirra_SettingsMachineVideoEncodings", ATTestAltirraSettingsMachineVideoEncodings },
		{ "Altirra_SettingsMachineDefaultsAndInvalidEnums", ATTestAltirraSettingsMachineDefaultsAndInvalidEnums },
		{ "Altirra_SettingsMachineCPUAndMemoryOptions", ATTestAltirraSettingsMachineCPUAndMemoryOptions },
		{ "Altirra_SettingsMachineFirmwareInternalReferences", ATTestAltirraSettingsMachineFirmwareInternalReferences },
		{ "Altirra_SettingsMachineFirmwareCustomAndFallback", ATTestAltirraSettingsMachineFirmwareCustomAndFallback },
		{ "Altirra_SettingsMachineFirmwareEmptyAndWrongKind", ATTestAltirraSettingsMachineFirmwareEmptyAndWrongKind },
		{ "Altirra_SettingsMachineStartupWriteAndRoundTrip", ATTestAltirraSettingsMachineStartupWriteAndRoundTrip },
		{ "Altirra_SettingsMachineStartupMissingPreservesCurrent", ATTestAltirraSettingsMachineStartupMissingPreservesCurrent },
		{ "Altirra_SettingsMachineNoImplicitReset", ATTestAltirraSettingsMachineNoImplicitReset },
		{ "Altirra_SettingsMachineLoadedROMProfileRoundTrip", ATTestAltirraSettingsMachineLoadedROMProfileRoundTrip },
		{ "Altirra_SettingsMachineProfileInheritance", ATTestAltirraSettingsMachineProfileInheritance },
		{ "Altirra_SettingsColorDefaultColorSettings", ATTestAltirraSettingsColorDefaultColorSettings },
		{ "Altirra_SettingsColorRawRegistryFormat", ATTestAltirraSettingsColorRawRegistryFormat },
		{ "Altirra_SettingsColorCustomRoundTrip", ATTestAltirraSettingsColorCustomRoundTrip },
		{ "Altirra_SettingsColorPresetAndInvalidTag", ATTestAltirraSettingsColorPresetAndInvalidTag },
		{ "Altirra_SettingsColorMissingAndEmptyPresetTags", ATTestAltirraSettingsColorMissingAndEmptyPresetTags },
		{ "Altirra_SettingsColorMissingHueAndNonFiniteFallback", ATTestAltirraSettingsColorMissingHueAndNonFiniteFallback },
		{ "Altirra_SettingsColorSeparatePALSetting", ATTestAltirraSettingsColorSeparatePALSetting },
		{ "Altirra_SettingsProfileChoicesVisibleDefault", ATTestAltirraSettingsProfileChoicesVisibleDefault },
		{ "Altirra_SettingsProfileChoicesFilteringAndOrder", ATTestAltirraSettingsProfileChoicesFilteringAndOrder },
		{ "Altirra_SettingsProfileChoicesOwnedSnapshotAndRefresh", ATTestAltirraSettingsProfileChoicesOwnedSnapshotAndRefresh },
		{ "Altirra_SettingsProfileChoicesReuseAndNoMutation", ATTestAltirraSettingsProfileChoicesReuseAndNoMutation },
		{ "Altirra_SettingsInputMapsNestedSortedAndTail", ATTestAltirraSettingsInputMapsNestedSortedAndTail },
		{ "Altirra_SettingsInputMapsRoundTrip", ATTestAltirraSettingsInputMapsRoundTrip },
		{ "Altirra_SettingsInputMapsStopsAtFirstGap", ATTestAltirraSettingsInputMapsStopsAtFirstGap },
		{ "Altirra_SettingsInputMapsEmptyAndMalformedDefaults", ATTestAltirraSettingsInputMapsEmptyAndMalformedDefaults },
		{ "Altirra_SettingsInputMapsReloadReleasesOldActivity", ATTestAltirraSettingsInputMapsReloadReleasesOldActivity },
		{ "Altirra_SettingsInputMapsDefinitionsBeforeSelections", ATTestAltirraSettingsInputMapsDefinitionsBeforeSelections },
		{ "Altirra_SettingsDevicesRealTreeReplacement", ATTestAltirraSettingsDevicesRealTreeReplacement },
		{ "Altirra_SettingsDevicesMissingAndMalformedJSON", ATTestAltirraSettingsDevicesMissingAndMalformedJSON },
		{ "Altirra_SettingsDevicesDiskBroadcast", ATTestAltirraSettingsDevicesDiskBroadcast },
		{ "Altirra_SettingsDevicesDiskMissingAndInvalidDefaults", ATTestAltirraSettingsDevicesDiskMissingAndInvalidDefaults },
		{ "Altirra_SettingsMediaDiskWriteFormatAndSlots", ATTestAltirraSettingsMediaDiskWriteFormatAndSlots },
		{ "Altirra_SettingsMediaDiskModeLoadAndDisable", ATTestAltirraSettingsMediaDiskModeLoadAndDisable },
		{ "Altirra_SettingsMediaDiskInvalidModePreservesMounted", ATTestAltirraSettingsMediaDiskInvalidModePreservesMounted },
		{ "Altirra_SettingsMediaDiskATRRoundTrip", ATTestAltirraSettingsMediaDiskATRRoundTrip },
		{ "Altirra_SettingsMediaWildcardAndClientGate", ATTestAltirraSettingsMediaWildcardAndClientGate },
		{ "Altirra_SettingsMediaClientOnlySave", ATTestAltirraSettingsMediaClientOnlySave },
		{ "Altirra_SettingsMediaSDFSWildcard", ATTestAltirraSettingsMediaSDFSWildcard },
		{ "Altirra_SettingsMediaCartridgePathsAndModes", ATTestAltirraSettingsMediaCartridgePathsAndModes },
		{ "Altirra_SettingsMediaSpecialCartridges", ATTestAltirraSettingsMediaSpecialCartridges },
		{ "Altirra_SettingsMedia5200DefaultFallback", ATTestAltirraSettingsMedia5200DefaultFallback },
		{ "Altirra_SettingsMediaCassettePersistence", ATTestAltirraSettingsMediaCassettePersistence },
		{ "Altirra_SettingsMediaReadFailureAndNoReset", ATTestAltirraSettingsMediaReadFailureAndNoReset },
		{ "Altirra_SettingsAccelerationWriteFormat", ATTestAltirraSettingsAccelerationWriteFormat },
		{ "Altirra_SettingsAccelerationCassetteRoundTrip", ATTestAltirraSettingsAccelerationCassetteRoundTrip },
		{ "Altirra_SettingsAccelerationMissingKeyDefaults", ATTestAltirraSettingsAccelerationMissingKeyDefaults },
		{ "Altirra_SettingsAccelerationInvalidEnumFallback", ATTestAltirraSettingsAccelerationInvalidEnumFallback },
		{ "Altirra_SettingsAccelerationVirtualScreenAndUIOrder", ATTestAltirraSettingsAccelerationVirtualScreenAndUIOrder },
		{ "Altirra_SettingsAccelerationDevicePatchRoundTrip", ATTestAltirraSettingsAccelerationDevicePatchRoundTrip },
		{ "Altirra_SettingsAccelerationRequiresUIHostAndDoesNotReset", ATTestAltirraSettingsAccelerationRequiresUIHostAndDoesNotReset },
		{ "Altirra_SettingsDebuggingSavedFields", ATTestAltirraSettingsDebuggingSavedFields },
		{ "Altirra_SettingsDebuggingRoundTripAndSyncOrder", ATTestAltirraSettingsDebuggingRoundTripAndSyncOrder },
		{ "Altirra_SettingsDebuggingMissingAndInvalidDefaults", ATTestAltirraSettingsDebuggingMissingAndInvalidDefaults },
		{ "Altirra_SettingsDebuggingNoDebuggerReadAndWrite", ATTestAltirraSettingsDebuggingNoDebuggerReadAndWrite },
		{ "Altirra_SettingsDebuggingNoImplicitReset", ATTestAltirraSettingsDebuggingNoImplicitReset },
		{ "Altirra_SettingsDebuggingHistorySyncBothDirections", ATTestAltirraSettingsDebuggingHistorySyncBothDirections },
		{ "Altirra_SettingsSoundWriteUsesRegistryContract", ATTestAltirraSettingsSoundWriteUsesRegistryContract },
		{ "Altirra_SettingsSoundRoundTripRealState", ATTestAltirraSettingsSoundRoundTripRealState },
		{ "Altirra_SettingsSoundMissingValueDefaults", ATTestAltirraSettingsSoundMissingValueDefaults },
		{ "Altirra_SettingsSoundVolumeFallback", ATTestAltirraSettingsSoundVolumeFallback },
		{ "Altirra_SettingsSoundEnumAndNumericSettings", ATTestAltirraSettingsSoundEnumAndNumericSettings },
		{ "Altirra_SettingsSoundDriveBroadcast", ATTestAltirraSettingsSoundDriveBroadcast },
		{ "Altirra_SettingsInputDefaultsPreserveLiveValues", ATTestAltirraSettingsInputDefaultsPreserveLiveValues },
		{ "Altirra_SettingsInputWriteRegistryFormat", ATTestAltirraSettingsInputWriteRegistryFormat },
		{ "Altirra_SettingsInputReadValuesAndRebuildOrder", ATTestAltirraSettingsInputReadValuesAndRebuildOrder },
		{ "Altirra_SettingsInputInvalidKeyboardMapIsIgnored", ATTestAltirraSettingsInputInvalidKeyboardMapIsIgnored },
		{ "Altirra_SettingsInputInvalidEnumsUseOriginalFallbacks", ATTestAltirraSettingsInputInvalidEnumsUseOriginalFallbacks },
		{ "Altirra_SettingsInputNonfiniteTransformPowersUseManagerNormalization", ATTestAltirraSettingsInputNonfiniteTransformPowersUseManagerNormalization },
		{ "Altirra_SettingsInputSelectionsUseHardwareDefault", ATTestAltirraSettingsInputSelectionsUseHardwareDefault },
		{ "Altirra_SettingsInputHostPreflightIsTransactional", ATTestAltirraSettingsInputHostPreflightIsTransactional },
		{ "Altirra_SettingsViewWriteFormat", ATTestAltirraSettingsViewWriteFormat },
		{ "Altirra_SettingsViewReadRoundTripAndOrder", ATTestAltirraSettingsViewReadRoundTripAndOrder },
		{ "Altirra_SettingsViewMissingAndInvalidDefaults", ATTestAltirraSettingsViewMissingAndInvalidDefaults },
		{ "Altirra_SettingsViewFloatFallbackAndClamps", ATTestAltirraSettingsViewFloatFallbackAndClamps },
		{ "Altirra_SettingsViewRequiresCompleteHost", ATTestAltirraSettingsViewRequiresCompleteHost },
		{ "Altirra_SettingsViewResizeOrderingAndNoReset", ATTestAltirraSettingsViewResizeOrderingAndNoReset },
		{ "Altirra_SettingsSessionSpeedStorageAndRoundTrip", ATTestAltirraSettingsSessionSpeedStorageAndRoundTrip },
		{ "Altirra_SettingsSessionSpeedDefaultsAndInvalidEnum", ATTestAltirraSettingsSessionSpeedDefaultsAndInvalidEnum },
		{ "Altirra_SettingsSessionEnvironmentStorage", ATTestAltirraSettingsSessionEnvironmentStorage },
		{ "Altirra_SettingsSessionEnvironmentLoadAndMasks", ATTestAltirraSettingsSessionEnvironmentLoadAndMasks },
		{ "Altirra_SettingsSessionBootStorageAndRoundTrip", ATTestAltirraSettingsSessionBootStorageAndRoundTrip },
		{ "Altirra_SettingsSessionBootMergeAndFallbacks", ATTestAltirraSettingsSessionBootMergeAndFallbacks },
		{ "Altirra_SettingsSessionFullscreenDirectionAndDefault", ATTestAltirraSettingsSessionFullscreenDirectionAndDefault },
		{ "Altirra_SettingsSessionCallbackValidation", ATTestAltirraSettingsSessionCallbackValidation },
		{ "Altirra_SettingsSessionNoImplicitReset", ATTestAltirraSettingsSessionNoImplicitReset },
		{ "Altirra_SpeedTimingAllStandardModeCombinations", ATTestAltirraSpeedTimingAllStandardModeCombinations },
		{ "Altirra_SpeedTimingModifierSlowAndTurboOrder", ATTestAltirraSpeedTimingModifierSlowAndTurboOrder },
		{ "Altirra_SpeedTimingModifierRateClamps", ATTestAltirraSpeedTimingModifierRateClamps },
		{ "Altirra_SpeedTimingFloatTablePrecision", ATTestAltirraSpeedTimingFloatTablePrecision },
		{ "Altirra_SpeedTimingNonfiniteModifierBehavior", ATTestAltirraSpeedTimingNonfiniteModifierBehavior },
		{ "Altirra_SpeedTimingNonfiniteSlowScaleAndDeterminism", ATTestAltirraSpeedTimingNonfiniteSlowScaleAndDeterminism },
		{ "Altirra_SpeedTimingUnknownStandardFallback", ATTestAltirraSpeedTimingUnknownStandardFallback },
		{ "Altirra_WindowCaptionGrammar", ATTestAltirraWindowCaptionGrammar },
		{ "Altirra_WindowCaptionConditionalRopes", ATTestAltirraWindowCaptionConditionalRopes },
		{ "Altirra_WindowCaptionInterpolation", ATTestAltirraWindowCaptionInterpolation },
		{ "Altirra_WindowCaptionInvalidAndErrorPositions", ATTestAltirraWindowCaptionInvalidAndErrorPositions },
		{ "Altirra_WindowCaptionLiteralAndBranchLimits", ATTestAltirraWindowCaptionLiteralAndBranchLimits },
		{ "Altirra_WindowCaptionDefaultsAndFallback", ATTestAltirraWindowCaptionDefaultsAndFallback },
		{ "Altirra_WindowCaptionHostServices", ATTestAltirraWindowCaptionHostServices },
		{ "Altirra_WindowCaptionRealSimulatorMetadata", ATTestAltirraWindowCaptionRealSimulatorMetadata },
		{ "Altirra_WindowCaptionPeriodicAndSuppression", ATTestAltirraWindowCaptionPeriodicAndSuppression },
		{ "Altirra_WindowCaptionNoSimulationMutation", ATTestAltirraWindowCaptionNoSimulationMutation },
		{ "Altirra_UIActivityInactivePausesRealMachine", ATTestAltirraUIActivityInactivePausesRealMachine },
		{ "Altirra_UIActivityDisabledAllowsInactiveProgress", ATTestAltirraUIActivityDisabledAllowsInactiveProgress },
		{ "Altirra_UIActivityTransitionsResumeWithoutReset", ATTestAltirraUIActivityTransitionsResumeWithoutReset },
		{ "Altirra_UIActivityPreservesManualAndDebuggerStops", ATTestAltirraUIActivityPreservesManualAndDebuggerStops },
		{ "Altirra_PowerOnDelayAssignmentIsNonDestructive", ATTestAltirraPowerOnDelayAssignmentIsNonDestructive },
		{ "Altirra_PowerOnDelayPreservesDebuggerStop", ATTestAltirraPowerOnDelayPreservesDebuggerStop },
		{ "Altirra_PowerOnDelayExactNTSCThreshold", ATTestAltirraPowerOnDelayExactNTSCThreshold },
		{ "Altirra_PowerOnDelayExactPALThreshold", ATTestAltirraPowerOnDelayExactPALThreshold },
		{ "Altirra_PowerOnDelayAutoNoneAndComputerOnlyReset", ATTestAltirraPowerOnDelayAutoNoneAndComputerOnlyReset },
		{ "Altirra_PowerOnDelayChangeAppliesOnNextColdReset", ATTestAltirraPowerOnDelayChangeAppliesOnNextColdReset },
		{ "Altirra_MenuDefinitionPortableTopLevelOrder", ATTestAltirraMenuDefinitionPortableTopLevelOrder },
		{ "Altirra_MenuDefinitionPortableFileAndSystemCommands", ATTestAltirraMenuDefinitionPortableFileAndSystemCommands },
		{ "Altirra_MenuDefinitionPortableDynamicIdentityAndSeparators", ATTestAltirraMenuDefinitionPortableDynamicIdentityAndSeparators },
		{ "Altirra_MenuDefinitionPortableWindowsNewlinesAndMnemonics", ATTestAltirraMenuDefinitionPortableWindowsNewlinesAndMnemonics },
		{ "Altirra_MenuDefinitionPortableRejectsInvalidIndentation", ATTestAltirraMenuDefinitionPortableRejectsInvalidIndentation },
		{ "Altirra_MenuDefinitionPortableRejectsMalformedBracesAndSpecials", ATTestAltirraMenuDefinitionPortableRejectsMalformedBracesAndSpecials },
		{ "Altirra_BootStorageDefaultMatchesSettingsSession", ATTestAltirraBootStorageDefaultMatchesSettingsSession },
		{ "Altirra_BootStorageDirtyMaskSelectionAndFormatting", ATTestAltirraBootStorageDirtyMaskSelectionAndFormatting },
		{ "Altirra_BootStorageReplacementPromptIgnoresUnselectedDirtySlots", ATTestAltirraBootStorageReplacementPromptIgnoresUnselectedDirtySlots },
		{ "Altirra_BootStoragePromptPreservesMachine", ATTestAltirraBootStoragePromptPreservesMachine },
		{ "Altirra_BootStorageUnloadMaskPreservesOtherMedia", ATTestAltirraBootStorageUnloadMaskPreservesOtherMedia },
		{ "Altirra_BootStorageZeroMaskStillUnloadsProgramOnly", ATTestAltirraBootStorageZeroMaskStillUnloadsProgramOnly },
		{ "Altirra_UIResetPolicyConfiguredDefault", ATTestAltirraUIResetPolicyConfiguredDefault },
		{ "Altirra_UIResetPolicyFlagUpdatesPreserveUnrelatedBits", ATTestAltirraUIResetPolicyFlagUpdatesPreserveUnrelatedBits },
		{ "Altirra_UIResetPolicyEnabledAtColdResetTickZero", ATTestAltirraUIResetPolicyEnabledAtColdResetTickZero },
		{ "Altirra_UIResetPolicyEnabledAfterRealMachineTicks", ATTestAltirraUIResetPolicyEnabledAfterRealMachineTicks },
		{ "Altirra_UIResetPolicyForcedResetIgnoresAutoFlags", ATTestAltirraUIResetPolicyForcedResetIgnoresAutoFlags },
		{ "Altirra_UIResetPolicyCoreSettersDoNotImplicitlyReset", ATTestAltirraUIResetPolicyCoreSettersDoNotImplicitlyReset },
		{ "Altirra_BootSeedEditBoundaries", ATTestAltirraBootSeedEditBoundaries },
		{ "Altirra_BootSeedEditRejectsWithoutMutation", ATTestAltirraBootSeedEditRejectsWithoutMutation },
		{ "Altirra_BootSeedCaptions", ATTestAltirraBootSeedCaptions },
		{ "Altirra_BootLockedSeedAppliesOnColdReset", ATTestAltirraBootLockedSeedAppliesOnColdReset },
		{ "Altirra_BootDefaultsAndSettingsRoundTrip", ATTestAltirraBootDefaultsAndSettingsRoundTrip },
		{ "Altirra_DisplayFrameAllStretchModes", ATTestAltirraDisplayFrameAllStretchModes },
		{ "Altirra_DisplayFrameSmallScaleSnapZoomAndPan", ATTestAltirraDisplayFrameSmallScaleSnapZoomAndPan },
		{ "Altirra_DisplayFrameInvalidGeometry", ATTestAltirraDisplayFrameInvalidGeometry },
		{ "Altirra_DisplayFilterCycleAndModes", ATTestAltirraDisplayFilterCycleAndModes },
		{ "Altirra_DisplayFilterSharpnessAndArtifacting", ATTestAltirraDisplayFilterSharpnessAndArtifacting },
		{ "Altirra_DisplayPanDragSignedAndScaled", ATTestAltirraDisplayPanDragSignedAndScaled },
		{ "Altirra_DisplayZoomWindowsCurveAndPanCompensation", ATTestAltirraDisplayZoomWindowsCurveAndPanCompensation },
		{ "Altirra_DisplayZoomRepeatedAndClamped", ATTestAltirraDisplayZoomRepeatedAndClamped },
		{ "Altirra_DisplayPanZoomEmptyAndInvalidInputs", ATTestAltirraDisplayPanZoomEmptyAndInvalidInputs },
		{ "Altirra_LightPenCalibrationPromptsAndReferenceStep", ATTestAltirraLightPenCalibrationPromptsAndReferenceStep },
		{ "Altirra_LightPenCalibrationBothTriggerPhases", ATTestAltirraLightPenCalibrationBothTriggerPhases },
		{ "Altirra_LightPenCalibrationSignedCorrection", ATTestAltirraLightPenCalibrationSignedCorrection },
		{ "Altirra_LightPenCalibrationRejectsOverflowingCorrection", ATTestAltirraLightPenCalibrationRejectsOverflowingCorrection },
		{ "Altirra_LightPenCalibrationCompleteIsTerminal", ATTestAltirraLightPenCalibrationCompleteIsTerminal },
		{ "Altirra_LightPenSettingsParserSigned32Boundaries", ATTestAltirraLightPenSettingsParserSigned32Boundaries },
		{ "Altirra_LightPenSettingsParserRejectsAtomically", ATTestAltirraLightPenSettingsParserRejectsAtomically },
		{ "Altirra_LightPenSettingsSnapshotAndAtomicApply", ATTestAltirraLightPenSettingsSnapshotAndAtomicApply },
		{ "Altirra_LightPenNoiseModeLabels", ATTestAltirraLightPenNoiseModeLabels },
		{ "Altirra_LightPenSettingsExchangeRoundTrip", ATTestAltirraLightPenSettingsExchangeRoundTrip },
		{ "Altirra_LightPenSettingsExchangeMalformedNoiseFallback", ATTestAltirraLightPenSettingsExchangeMalformedNoiseFallback },
		{ "Altirra_FullscreenHiddenRequestsAreDeferred", ATTestAltirraFullscreenHiddenRequestsAreDeferred },
		{ "Altirra_FullscreenDuplicateRequestsAreNoOps", ATTestAltirraFullscreenDuplicateRequestsAreNoOps },
		{ "Altirra_FullscreenCoalescesAndReversesInFlightRequest", ATTestAltirraFullscreenCoalescesAndReversesInFlightRequest },
		{ "Altirra_FullscreenExternalWillAndDidAdoptNativeState", ATTestAltirraFullscreenExternalWillAndDidAdoptNativeState },
		{ "Altirra_FullscreenFailurePinsActualUntilExplicitRetry", ATTestAltirraFullscreenFailurePinsActualUntilExplicitRetry },
		{ "Altirra_FullscreenInstancesAreIndependent", ATTestAltirraFullscreenInstancesAreIndependent },
		{ "Altirra_KeyboardLayoutDefaultsAndValidation", ATTestAltirraKeyboardLayoutDefaultsAndValidation },
		{ "Altirra_KeyboardLayoutNaturalAndRawMaps", ATTestAltirraKeyboardLayoutNaturalAndRawMaps },
		{ "Altirra_KeyboardLayoutArrowModifierModes", ATTestAltirraKeyboardLayoutArrowModifierModes },
		{ "Altirra_KeyboardLayoutFunctionConsoleBreakAndKeypadMappings", ATTestAltirraKeyboardLayoutFunctionConsoleBreakAndKeypadMappings },
		{ "Altirra_KeyboardLayoutPackedFormatAndScanCodeBounds", ATTestAltirraKeyboardLayoutPackedFormatAndScanCodeBounds },
		{ "Altirra_KeyboardLayoutCustomMapSortingAndDuplicates", ATTestAltirraKeyboardLayoutCustomMapSortingAndDuplicates },
		{ "Altirra_KeyboardLayoutLookupBoundaries", ATTestAltirraKeyboardLayoutLookupBoundaries },
		{ "Altirra_KeyboardLayoutInstancesAreIndependent", ATTestAltirraKeyboardLayoutInstancesAreIndependent },
		{ "Altirra_KeyboardSettingsExactEncodingAndRoundTrip", ATTestAltirraKeyboardSettingsExactEncodingAndRoundTrip },
		{ "Altirra_KeyboardSettingsDefaultsAndMalformedEnums", ATTestAltirraKeyboardSettingsDefaultsAndMalformedEnums },
		{ "Altirra_KeyboardSettingsBinaryLimitsAndEmptyClear", ATTestAltirraKeyboardSettingsBinaryLimitsAndEmptyClear },
		{ "Altirra_KeyboardSettingsMissingHostIsRejectedBeforeMutation", ATTestAltirraKeyboardSettingsMissingHostIsRejectedBeforeMutation },
		{ "Dita_AccelFormatResetsOutputAndFormatsPlainKeys", ATTestDitaAccelFormatResetsOutputAndFormatsPlainKeys },
		{ "Dita_AccelFormatOrdersModifiersAndKeepsUnknownPrefixes", ATTestDitaAccelFormatOrdersModifiersAndKeepsUnknownPrefixes },
		{ "Dita_AccelFormatFormatsEveryModifierCombination", ATTestDitaAccelFormatFormatsEveryModifierCombination },
		{ "Dita_AccelFormatPrefixesKeyUp", ATTestDitaAccelFormatPrefixesKeyUp },
		{ "Dita_AccelFormatCookedIgnoresModifiersAndQuotesText", ATTestDitaAccelFormatCookedIgnoresModifiersAndQuotesText },
		{ "Dita_AccelFormatCookedControlCharacterNames", ATTestDitaAccelFormatCookedControlCharacterNames },
		{ "Dita_AccelFormatUsesBmpCodeUnitAndResetsBetweenCalls", ATTestDitaAccelFormatUsesBmpCodeUnitAndResetsBetweenCalls },
		{ "Dita_AccelFormatEmptyResolverPreservesStructuralOutput", ATTestDitaAccelFormatEmptyResolverPreservesStructuralOutput },
		{ "Dita_AccelFormatPassesVirtualKeysAndFlagsToResolver", ATTestDitaAccelFormatPassesVirtualKeysAndFlagsToResolver },
		{ "ATNativeUI_AccelEditModelBindSnapshotsAliasedArguments", ATTestATNativeUIAccelEditModelBindSnapshotsAliasedArguments },
		{ "ATNativeUI_AccelEditModelOwnsCatalogAndBindings", ATTestATNativeUIAccelEditModelOwnsCatalogAndBindings },
		{ "ATNativeUI_AccelEditModelWildcardFilterSortedIndices", ATTestATNativeUIAccelEditModelWildcardFilterSortedIndices },
		{ "ATNativeUI_AccelEditModelLoadCopyRoundTripAndAtomicCounts", ATTestATNativeUIAccelEditModelLoadCopyRoundTripAndAtomicCounts },
		{ "ATNativeUI_AccelEditModelSortAxesRotationAndDirections", ATTestATNativeUIAccelEditModelSortAxesRotationAndDirections },
		{ "ATNativeUI_AccelEditModelConflictEqualityAcrossContexts", ATTestATNativeUIAccelEditModelConflictEqualityAcrossContexts },
		{ "ATNativeUI_AccelEditModelBindRejectsEmptyAndFallsBackContext", ATTestATNativeUIAccelEditModelBindRejectsEmptyAndFallsBackContext },
		{ "ATNativeUI_AccelEditModelRemoveAndTableStagingIsolation", ATTestATNativeUIAccelEditModelRemoveAndTableStagingIsolation },
		{ "ATNativeUI_AccelEditModelLoadInvalidIsAtomic", ATTestATNativeUIAccelEditModelLoadInvalidIsAtomic },
		{ "NativeUI_ProgressParentNestedScopesRestoreInLifoOrder", ATTestNativeUIProgressParentNestedScopesRestoreInLifoOrder },
		{ "NativeUI_ProgressParentNullAndExceptionRestore", ATTestNativeUIProgressParentNullAndExceptionRestore },
		{ "Core_ProgressHandlerGetterAndExactForwarding", ATTestCoreProgressHandlerGetterAndExactForwarding },
		{ "Core_ProgressRAIIEndsExactlyOnce", ATTestCoreProgressRAIIEndsExactlyOnce },
		{ "Core_ProgressNullHandlerIsSafeAndGetterReflectsNull", ATTestCoreProgressNullHandlerIsSafeAndGetterReflectsNull },
		{ "Core_RunTaskHandledAndFallbackExecuteOnce", ATTestCoreRunTaskHandledAndFallbackExecuteOnce },
		{ "Core_RunTaskHandledCancellationDoesNotFallback", ATTestCoreRunTaskHandledCancellationDoesNotFallback },
		{ "Core_RunTaskFallbackSwallowsCancellationAndPropagatesVisibleErrors", ATTestCoreRunTaskFallbackSwallowsCancellationAndPropagatesVisibleErrors },
		{ "Altirra_UIProgressStateRangeClampAndFormatting", ATTestAltirraUIProgressStateRangeClampAndFormatting },
		{ "Altirra_UIProgressStateTickWrapStatusAndCancellation", ATTestAltirraUIProgressStateTickWrapStatusAndCancellation },
		{ "Altirra_UIProgressTaskSnapshotAndCallbackCoalescing", ATTestAltirraUIProgressTaskSnapshotAndCallbackCoalescing },
		{ "Altirra_UIProgressTaskFormattedVRequestAndCancellation", ATTestAltirraUIProgressTaskFormattedVRequestAndCancellation },
		{ "Altirra_UIProgressTaskConcurrentUpdates", ATTestAltirraUIProgressTaskConcurrentUpdates },
		{ "Altirra_UIProgressPositionMapping", ATTestAltirraUIProgressPositionMapping },
		{ "NativeUI_PostedCallsFIFOAndOwnedCaptures", ATTestNativeUIPostedCallsFIFOAndOwnedCaptures },
		{ "NativeUI_PostedCallsEmptyLeavesOutputUntouched", ATTestNativeUIPostedCallsEmptyLeavesOutputUntouched },
		{ "NativeUI_PostedCallsReleasePriorCaptureOutsideLock", ATTestNativeUIPostedCallsReleasePriorCaptureOutsideLock },
		{ "NativeUI_PostedCallsExceptionAndReentrantEnqueue", ATTestNativeUIPostedCallsExceptionAndReentrantEnqueue },
		{ "NativeUI_PostedCallsConcurrentProducersDrainExactlyOnceInOrder", ATTestNativeUIPostedCallsConcurrentProducersDrainExactlyOnceInOrder },
		{ "Altirra_UICommandCatalogSortedUniqueAndStable", ATTestAltirraUICommandCatalogSortedUniqueAndStable },
		{ "Altirra_UICommandCatalogContainsEveryDefaultAcceleratorCommand", ATTestAltirraUICommandCatalogContainsEveryDefaultAcceleratorCommand },
		{ "Altirra_UICommandCatalogIncludesRegisteredAndHiddenCommands", ATTestAltirraUICommandCatalogIncludesRegisteredAndHiddenCommands },
		{ "Altirra_UICommandCatalogContainsAllNamespaces", ATTestAltirraUICommandCatalogContainsAllNamespaces },
		{ "Dita_AccelTableOwnsAndCopiesCommands", ATTestDitaAccelTableOwnsAndCopiesCommands },
		{ "Dita_AccelTableAddRangeOrderingAndFirstMatch", ATTestDitaAccelTableAddRangeOrderingAndFirstMatch },
		{ "Dita_AccelTableDistinguishesModifierBits", ATTestDitaAccelTableDistinguishesModifierBits },
		{ "Dita_AccelTableRemoveBoundsAndSwap", ATTestDitaAccelTableRemoveBoundsAndSwap },
		{ "Dita_AccelTableSaveWritesExactDeltaAndPreservesUnrelatedValues", ATTestDitaAccelTableSaveWritesExactDeltaAndPreservesUnrelatedValues },
		{ "Dita_AccelTableSaveDeleteUsesEnumeratedValueName", ATTestDitaAccelTableSaveDeleteUsesEnumeratedValueName },
		{ "Dita_AccelTableLoadOverridesSuppressBaseAndPreserveUnknownCommands", ATTestDitaAccelTableLoadOverridesSuppressBaseAndPreserveUnknownCommands },
		{ "Dita_AccelTableLoadSaveReloadPreservesOverridesAndNewDefaults", ATTestDitaAccelTableLoadSaveReloadPreservesOverridesAndNewDefaults },
		{ "Dita_AccelTableLoadNameParsingAndWrongValueTypes", ATTestDitaAccelTableLoadNameParsingAndWrongValueTypes },
		{ "Altirra_KeyboardAcceleratorsPortableExactDefaultTablesAndOrder", ATTestAltirraKeyboardAcceleratorsPortableExactDefaultTablesAndOrder },
		{ "Altirra_KeyboardAcceleratorsPortableResetIsIdempotent", ATTestAltirraKeyboardAcceleratorsPortableResetIsIdempotent },
		{ "Altirra_KeyboardAcceleratorsPortableInstancesAreIndependent", ATTestAltirraKeyboardAcceleratorsPortableInstancesAreIndependent },
		{ "Altirra_KeyboardAcceleratorsPortableOverridesAndClears", ATTestAltirraKeyboardAcceleratorsPortableOverridesAndClears },
		{ "Altirra_KeyboardAcceleratorsPortableContextFallbackAndPriority", ATTestAltirraKeyboardAcceleratorsPortableContextFallbackAndPriority },
		{ "Altirra_KeyboardAcceleratorsPortableModifierBits", ATTestAltirraKeyboardAcceleratorsPortableModifierBits },
		{ "Altirra_KeyboardAcceleratorsPortableKeyUpConsumesBeforeGlobalFallback", ATTestAltirraKeyboardAcceleratorsPortableKeyUpConsumesBeforeGlobalFallback },
		{ "Altirra_KeyboardAcceleratorsPortableConflictOrderAndFallback", ATTestAltirraKeyboardAcceleratorsPortableConflictOrderAndFallback },
		{ "Altirra_KeyboardAcceleratorsPortableCommandLookupCaseAndFallback", ATTestAltirraKeyboardAcceleratorsPortableCommandLookupCaseAndFallback },
		{ "Altirra_KeyboardAcceleratorsPortableInvalidContexts", ATTestAltirraKeyboardAcceleratorsPortableInvalidContexts },
		{ "Altirra_KeyboardCustomizeCatalogOrderAndSpecialKeys", ATTestAltirraKeyboardCustomizeCatalogOrderAndSpecialKeys },
		{ "Altirra_KeyboardCustomizeCaseInsensitiveFilter", ATTestAltirraKeyboardCustomizeCaseInsensitiveFilter },
		{ "Altirra_KeyboardCustomizeEditorSortOrder", ATTestAltirraKeyboardCustomizeEditorSortOrder },
		{ "Altirra_KeyboardCustomizeBindReplacementAndPreservation", ATTestAltirraKeyboardCustomizeBindReplacementAndPreservation },
		{ "Altirra_KeyboardCustomizeRemoveSingleRow", ATTestAltirraKeyboardCustomizeRemoveSingleRow },
		{ "Altirra_KeyboardCustomizeATKMapRoundTripAndSchema", ATTestAltirraKeyboardCustomizeATKMapRoundTripAndSchema },
		{ "Altirra_KeyboardCustomizeATKMapDuplicateAndRangeRules", ATTestAltirraKeyboardCustomizeATKMapDuplicateAndRangeRules },
		{ "Altirra_KeyboardCustomizeATKMapMalformedAtomicAndLimit", ATTestAltirraKeyboardCustomizeATKMapMalformedAtomicAndLimit },
		{ "Altirra_KeyboardCustomizeATKMapUTFEncodingsAndBMPBoundary", ATTestAltirraKeyboardCustomizeATKMapUTFEncodingsAndBMPBoundary },
		{ "Altirra_EnhancedTextNoneClearsWithoutAdvancing", ATTestAltirraEnhancedTextNoneClearsWithoutAdvancing },
		{ "Altirra_EnhancedTextSoftwareScreenAndCursor", ATTestAltirraEnhancedTextSoftwareScreenAndCursor },
		{ "Altirra_EnhancedTextSoftwareInverseAndCustomGlyph", ATTestAltirraEnhancedTextSoftwareInverseAndCustomGlyph },
		{ "Altirra_EnhancedTextDefaultFontClassification", ATTestAltirraEnhancedTextDefaultFontClassification },
		{ "Altirra_EnhancedTextHardwareModeHistoryAndScales", ATTestAltirraEnhancedTextHardwareModeHistoryAndScales },
		{ "Altirra_EnhancedTextHardwareATASCIIAndInverse", ATTestAltirraEnhancedTextHardwareATASCIIAndInverse },
		{ "Altirra_EnhancedTextSnapshotSurvivesModeAndScreenChanges", ATTestAltirraEnhancedTextSnapshotSurvivesModeAndScreenChanges },
		{ "Altirra_SettingsTags", ATTestAltirraSettingsTags },
		{ "Altirra_SettingsMetadata", ATTestAltirraSettingsMetadata },
		{ "Altirra_SettingsEnumeration", ATTestAltirraSettingsEnumeration },
		{ "Altirra_SettingsFindName", ATTestAltirraSettingsFindName },
		{ "Altirra_SettingsIdGeneration", ATTestAltirraSettingsIdGeneration },
		{ "Altirra_SettingsStockProfiles", ATTestAltirraSettingsStockProfiles },
		{ "Altirra_SettingsDefaultMapping", ATTestAltirraSettingsDefaultMapping },
		{ "Altirra_SettingsDeleteDefault", ATTestAltirraSettingsDeleteDefault },
		{ "Altirra_SettingsSavedFallback", ATTestAltirraSettingsSavedFallback },
		{ "Altirra_SettingsInheritance", ATTestAltirraSettingsInheritance },
		{ "Altirra_SettingsCycleFallback", ATTestAltirraSettingsCycleFallback },
		{ "Altirra_SettingsCategoryOrder", ATTestAltirraSettingsCategoryOrder },
		{ "Altirra_SettingsSaveRouting", ATTestAltirraSettingsSaveRouting },
		{ "Altirra_SettingsSavedMaskMerge", ATTestAltirraSettingsSavedMaskMerge },
		{ "Altirra_SettingsFailedSaveMask", ATTestAltirraSettingsFailedSaveMask },
		{ "Altirra_SettingsSaveSuppression", ATTestAltirraSettingsSaveSuppression },
		{ "Altirra_SettingsSwitchSequence", ATTestAltirraSettingsSwitchSequence },
		{ "Altirra_SettingsLoadLast", ATTestAltirraSettingsLoadLast },
		{ "Altirra_SettingsResetFlag", ATTestAltirraSettingsResetFlag },
		{ "Altirra_SettingsMissingHost", ATTestAltirraSettingsMissingHost },
		{ "Altirra_SettingsCallbackRemoval", ATTestAltirraSettingsCallbackRemoval },
		{ "Altirra_SettingsCallbackDuplicates", ATTestAltirraSettingsCallbackDuplicates },
		{ "Altirra_SettingsCallbackGrowth", ATTestAltirraSettingsCallbackGrowth },
		{ "Altirra_SettingsCallbackProfileNotifications", ATTestAltirraSettingsCallbackProfileNotifications },
		{ "Altirra_SettingsCallbackOwnerLifetime", ATTestAltirraSettingsCallbackOwnerLifetime },
		{ "Altirra_SettingsCallbackReentry", ATTestAltirraSettingsCallbackReentry },
		{ "Altirra_SettingsCallbackException", ATTestAltirraSettingsCallbackException },
		{ "Altirra_SettingsHostDetach", ATTestAltirraSettingsHostDetach },
		{ "Altirra_SettingsHostDetachFromCallback", ATTestAltirraSettingsHostDetachFromCallback },
		{ "Altirra_SettingsSwitchDetach", ATTestAltirraSettingsSwitchDetach },
		{ "Altirra_SettingsNVRAMProfiles", ATTestAltirraSettingsNVRAMProfiles },
		{ "Altirra_SettingsNVRAMLegacy", ATTestAltirraSettingsNVRAMLegacy },
		{ "Altirra_SettingsNVRAMCategoryGate", ATTestAltirraSettingsNVRAMCategoryGate },
		{ "Altirra_AutoSaveRetention", ATTestAltirraAutoSaveRetention },
		{ "Altirra_AutoSaveRewindFarHistory", ATTestAltirraAutoSaveRewindFarHistory },
		{ "Altirra_AutoSaveViewLifetime", ATTestAltirraAutoSaveViewLifetime },
		{ "Altirra_AutoSaveShutdownPending", ATTestAltirraAutoSaveShutdownPending },
		{ "Altirra_AutoSaveEarlierSubscriberShutdown", ATTestAltirraAutoSaveEarlierSubscriberShutdown },
		{ "Altirra_AutoSaveCaptureFailure", ATTestAltirraAutoSaveCaptureFailure },
		{ "Altirra_AutoSaveApplyFailure", ATTestAltirraAutoSaveApplyFailure },
		{ "Altirra_AutoSaveInvalidSnapshot", ATTestAltirraAutoSaveInvalidSnapshot },
		{ "Altirra_AutoSaveNMIException", ATTestAltirraAutoSaveNMIException },
		{ "Altirra_AutoSaveCaptureReentry", ATTestAltirraAutoSaveCaptureReentry },
		{ "Altirra_AutoSaveCancelCapture", ATTestAltirraAutoSaveCancelCapture },
		{ "Altirra_AutoSaveResetDuringCapture", ATTestAltirraAutoSaveResetDuringCapture },
		{ "Altirra_AutoSaveCancelApply", ATTestAltirraAutoSaveCancelApply },
		{ "Altirra_AutoSaveApplyReentry", ATTestAltirraAutoSaveApplyReentry },
		{ "Altirra_AutoSaveReleaseDuringCapture", ATTestAltirraAutoSaveReleaseDuringCapture },
		{ "Altirra_AutoSaveReleaseDuringApply", ATTestAltirraAutoSaveReleaseDuringApply },
		{ "Altirra_AutoSaveRewindQueryCancellation", ATTestAltirraAutoSaveRewindQueryCancellation },
		{ "Altirra_AutoSaveCadenceQueryCancellation", ATTestAltirraAutoSaveCadenceQueryCancellation },
		{ "Altirra_AutoSaveQueryOwnerLifetime", ATTestAltirraAutoSaveQueryOwnerLifetime },
		{ "Altirra_AutoSaveDefaultClock", ATTestAltirraAutoSaveDefaultClock },
		{ "Altirra_AutoSaveEventException", ATTestAltirraAutoSaveEventException },
		{ "Altirra_AutoSaveDefaults", ATTestAltirraAutoSaveDefaults },
		{ "Altirra_AutoSaveConnections", ATTestAltirraAutoSaveConnections },
		{ "Altirra_AutoSaveNTSC", ATTestAltirraAutoSaveNTSC },
		{ "Altirra_AutoSavePAL", ATTestAltirraAutoSavePAL },
		{ "Altirra_AutoSaveWallClock", ATTestAltirraAutoSaveWallClock },
		{ "Altirra_AutoSaveMetadata", ATTestAltirraAutoSaveMetadata },
		{ "Altirra_AutoSaveImagePAR", ATTestAltirraAutoSaveImagePAR },
		{ "Altirra_AutoSaveDiskTransfer", ATTestAltirraAutoSaveDiskTransfer },
		{ "Altirra_AutoSaveNMI", ATTestAltirraAutoSaveNMI },
		{ "Altirra_AutoSaveWrongNMI", ATTestAltirraAutoSaveWrongNMI },
		{ "Altirra_AutoSaveDisablePending", ATTestAltirraAutoSaveDisablePending },
		{ "Altirra_AutoSaveResetPending", ATTestAltirraAutoSaveResetPending },
		{ "Altirra_AutoSaveRestoreCPUAndRAM", ATTestAltirraAutoSaveRestoreCPUAndRAM },
		{ "Altirra_AutoSaveRewindThreshold", ATTestAltirraAutoSaveRewindThreshold },
		{ "Altirra_AutoSaveBranchAndStaleView", ATTestAltirraAutoSaveBranchAndStaleView },
		{ "Altirra_AutoSaveDisableClears", ATTestAltirraAutoSaveDisableClears },
		{ "Altirra_AutoSaveResetHistory", ATTestAltirraAutoSaveResetHistory },
		{ "Altirra_AutoSaveAppendViews", ATTestAltirraAutoSaveAppendViews },
		{ "Altirra_AutoSaveSeparateMachines", ATTestAltirraAutoSaveSeparateMachines },
		{ "Altirra_DebuggerLogPlain", ATTestAltirraDebuggerLogPlain },
		{ "Altirra_DebuggerLogFormatted", ATTestAltirraDebuggerLogFormatted },
		{ "Altirra_DebuggerLogTags", ATTestAltirraDebuggerLogTags },
		{ "Altirra_DebuggerLogUnsignedTicks", ATTestAltirraDebuggerLogUnsignedTicks },
		{ "Altirra_DebuggerLogTapeTimes", ATTestAltirraDebuggerLogTapeTimes },
		{ "Altirra_DebuggerLogElapsedTimes", ATTestAltirraDebuggerLogElapsedTimes },
		{ "Altirra_DebuggerLogUnavailableContext", ATTestAltirraDebuggerLogUnavailableContext },
		{ "Altirra_DebuggerLogDisabledAndUnknown", ATTestAltirraDebuggerLogDisabledAndUnknown },
		{ "Altirra_DebuggerLogLongMessages", ATTestAltirraDebuggerLogLongMessages },
		{ "Altirra_DebuggerLogConsoleReentry", ATTestAltirraDebuggerLogConsoleReentry },
		{ "Altirra_DebuggerLogSecondaryReentry", ATTestAltirraDebuggerLogSecondaryReentry },
		{ "Altirra_DebuggerLogProviderReentry", ATTestAltirraDebuggerLogProviderReentry },
		{ "Altirra_DebuggerLogShutdownDuringConsole", ATTestAltirraDebuggerLogShutdownDuringConsole },
		{ "Altirra_DebuggerLogRebindDuringConsole", ATTestAltirraDebuggerLogRebindDuringConsole },
		{ "Altirra_DebuggerLogRebindDuringProvider", ATTestAltirraDebuggerLogRebindDuringProvider },
		{ "Altirra_DebuggerLogShutdownRestart", ATTestAltirraDebuggerLogShutdownRestart },
		{ "Altirra_DebuggerLogFileOutput", ATTestAltirraDebuggerLogFileOutput },
		{ "Altirra_DebuggerLogLiveBeam", ATTestAltirraDebuggerLogLiveBeam },
		{ "Altirra_DebuggerLogDeferredMachineAttachment", ATTestAltirraDebuggerLogDeferredMachineAttachment },
		{ "Altirra_DebuggerLogLiveTape", ATTestAltirraDebuggerLogLiveTape },
		{ "Altirra_DebuggerLogLiveClock", ATTestAltirraDebuggerLogLiveClock },
		{ "Altirra_DebuggerLogRequestedMetadata", ATTestAltirraDebuggerLogRequestedMetadata },
		{ "Altirra_DebugTargetInterfaces", ATTestAltirraDebugTargetInterfaces },
		{ "Altirra_DebugTargetModes", ATTestAltirraDebugTargetModes },
		{ "Altirra_DebugTargetLiveRegisters", ATTestAltirraDebugTargetLiveRegisters },
		{ "Altirra_DebugTargetNativeRegisters", ATTestAltirraDebugTargetNativeRegisters },
		{ "Altirra_DebugTargetEnterNative", ATTestAltirraDebugTargetEnterNative },
		{ "Altirra_DebugTargetRegisterWidths", ATTestAltirraDebugTargetRegisterWidths },
		{ "Altirra_DebugTargetEnterEmulation", ATTestAltirraDebugTargetEnterEmulation },
		{ "Altirra_DebugTargetMidInstruction", ATTestAltirraDebugTargetMidInstruction },
		{ "Altirra_DebugTargetSetPC", ATTestAltirraDebugTargetSetPC },
		{ "Altirra_DebugTargetBankedReadWrite", ATTestAltirraDebugTargetBankedReadWrite },
		{ "Altirra_DebugTargetReadSideEffects", ATTestAltirraDebugTargetReadSideEffects },
		{ "Altirra_DebugTargetBulkRead", ATTestAltirraDebugTargetBulkRead },
		{ "Altirra_DebugTargetAddressSpaces", ATTestAltirraDebugTargetAddressSpaces },
		{ "Altirra_DebugTargetBulkWrap", ATTestAltirraDebugTargetBulkWrap },
		{ "Altirra_DebugTargetTaggedBulkWrap", ATTestAltirraDebugTargetTaggedBulkWrap },
		{ "Altirra_DebugTargetSeparateMachines", ATTestAltirraDebugTargetSeparateMachines },
		{ "Altirra_DebugTargetRequiredServices", ATTestAltirraDebugTargetRequiredServices },
		{ "Altirra_DebugTargetDisassembly", ATTestAltirraDebugTargetDisassembly },
		{ "Altirra_DebugTargetClock", ATTestAltirraDebugTargetClock },
		{ "Altirra_DebugTargetHistoryEnable", ATTestAltirraDebugTargetHistoryEnable },
		{ "Altirra_DebugTargetHistoryGolden", ATTestAltirraDebugTargetHistoryGolden },
		{ "Altirra_DebugTargetHistoryRanges", ATTestAltirraDebugTargetHistoryRanges },
		{ "Altirra_DebugTargetHistoryRing", ATTestAltirraDebugTargetHistoryRing },
		{ "Altirra_DebugTargetHistoryOtherOwner", ATTestAltirraDebugTargetHistoryOtherOwner },
		{ "Altirra_MemoryManagerFastBanks", ATTestAltirraMemoryManagerFastBanks },
		{ "Altirra_MemoryManagerFastPartialBank", ATTestAltirraMemoryManagerFastPartialBank },
		{ "Altirra_MemoryManagerFastUnmappedBanks", ATTestAltirraMemoryManagerFastUnmappedBanks },
		{ "Altirra_MemoryManagerFastReadOnlyBanks", ATTestAltirraMemoryManagerFastReadOnlyBanks },
		{ "Altirra_OptionsDefaults", ATTestAltirraOptionsDefaults },
		{ "Altirra_OptionsLegacyLoad", ATTestAltirraOptionsLegacyLoad },
		{ "Altirra_OptionsSaveSchema", ATTestAltirraOptionsSaveSchema },
		{ "Altirra_OptionsEmptyLoad", ATTestAltirraOptionsEmptyLoad },
		{ "Altirra_OptionsEnums", ATTestAltirraOptionsEnums },
		{ "Altirra_OptionsDirtyGate", ATTestAltirraOptionsDirtyGate },
		{ "Altirra_OptionsNestedSave", ATTestAltirraOptionsNestedSave },
		{ "Altirra_OptionsFlashDefaults", ATTestAltirraOptionsFlashDefaults },
		{ "Altirra_OptionsResumeWithoutHold", ATTestAltirraOptionsResumeWithoutHold },
		{ "Altirra_OptionsCallbacks", ATTestAltirraOptionsCallbacks },
		{ "Altirra_OptionsCallbackRemoval", ATTestAltirraOptionsCallbackRemoval },
		{ "Altirra_OptionsCallbackReallocation", ATTestAltirraOptionsCallbackReallocation },
		{ "Altirra_OptionsCallbackReplacement", ATTestAltirraOptionsCallbackReplacement },
		{ "Altirra_OptionsCallbackOwnerLifetime", ATTestAltirraOptionsCallbackOwnerLifetime },
		{ "Altirra_OptionsCallbackReentry", ATTestAltirraOptionsCallbackReentry },
		{ "Altirra_OptionsCallbackImmediateRegistration", ATTestAltirraOptionsCallbackImmediateRegistration },
		{ "Altirra_OptionsDuplicateCallbacks", ATTestAltirraOptionsDuplicateCallbacks },
		{ "Altirra_KMKJZInterfaces", ATTestAltirraKMKJZInterfaces },
		{ "Altirra_KMKJZFactorySettings", ATTestAltirraKMKJZFactorySettings },
		{ "Altirra_KMKJZSettings", ATTestAltirraKMKJZSettings },
		{ "Altirra_KMKJZPBISelection", ATTestAltirraKMKJZPBISelection },
		{ "Altirra_KMKJZPBIIDChange", ATTestAltirraKMKJZPBIIDChange },
		{ "Altirra_KMKJZUnselectedControl", ATTestAltirraKMKJZUnselectedControl },
		{ "Altirra_KMKJZEmptyBus", ATTestAltirraKMKJZEmptyBus },
		{ "Altirra_KMKJZChildren", ATTestAltirraKMKJZChildren },
		{ "Altirra_KMKJZOwnership", ATTestAltirraKMKJZOwnership },
		{ "Altirra_KMKJZWordPIO", ATTestAltirraKMKJZWordPIO },
		{ "Altirra_KMKJZBytePIO", ATTestAltirraKMKJZBytePIO },
		{ "Altirra_KMKJZHighLatch", ATTestAltirraKMKJZHighLatch },
		{ "Altirra_KMKJZMultiSector", ATTestAltirraKMKJZMultiSector },
		{ "Altirra_KMKJZMasterSlave", ATTestAltirraKMKJZMasterSlave },
		{ "Altirra_KMKJZSlaveOnly", ATTestAltirraKMKJZSlaveOnly },
		{ "Altirra_KMKJZReadOnly", ATTestAltirraKMKJZReadOnly },
		{ "Altirra_KMKJZResetPIO", ATTestAltirraKMKJZResetPIO },
		{ "Altirra_KMKJZColdResetPIO", ATTestAltirraKMKJZColdResetPIO },
		{ "Altirra_KMKJZRTC", ATTestAltirraKMKJZRTC },
		{ "Altirra_KMKJZNVRAMGuard", ATTestAltirraKMKJZNVRAMGuard },
		{ "Altirra_KMKJZNVRAMProfile", ATTestAltirraKMKJZNVRAMProfile },
		{ "Altirra_KMKJZNVRAMInitial", ATTestAltirraKMKJZNVRAMInitial },
		{ "Altirra_KMKJZNVRAMManager", ATTestAltirraKMKJZNVRAMManager },
		{ "Altirra_KMKJZDiagnostics", ATTestAltirraKMKJZDiagnostics },
		{ "Altirra_KMKJZInitIdempotent", ATTestAltirraKMKJZInitIdempotent },
		{ "Altirra_KMKJZUninitialized", ATTestAltirraKMKJZUninitialized },
		{ "Altirra_KMKJZMissingServices", ATTestAltirraKMKJZMissingServices },
		{ "Altirra_KMKJZRestart", ATTestAltirraKMKJZRestart },
		{ "Altirra_KMKJZShutdownDisk", ATTestAltirraKMKJZShutdownDisk },
		{ "Altirra_KMKJZServicesIdempotent", ATTestAltirraKMKJZServicesIdempotent },
		{ "Altirra_KMKJZButtons", ATTestAltirraKMKJZButtons },
		{ "Altirra_KMKJZV1Banks", ATTestAltirraKMKJZV1Banks },
		{ "Altirra_KMKJZMainBanks", ATTestAltirraKMKJZMainBanks },
		{ "Altirra_KMKJZRAMBanks", ATTestAltirraKMKJZRAMBanks },
		{ "Altirra_KMKJZSDXBanks", ATTestAltirraKMKJZSDXBanks },
		{ "Altirra_KMKJZCartPassThrough", ATTestAltirraKMKJZCartPassThrough },
		{ "Altirra_KMKJZCartGating", ATTestAltirraKMKJZCartGating },
		{ "Altirra_KMKJZMainFlashID", ATTestAltirraKMKJZMainFlashID },
		{ "Altirra_KMKJZFlashPBIIsolation", ATTestAltirraKMKJZFlashPBIIsolation },
		{ "Altirra_KMKJZSDXFlashID", ATTestAltirraKMKJZSDXFlashID },
		{ "Altirra_KMKJZFlashProgram", ATTestAltirraKMKJZFlashProgram },
		{ "Altirra_KMKJZFlashErase", ATTestAltirraKMKJZFlashErase },
		{ "Altirra_KMKJZFlashReset", ATTestAltirraKMKJZFlashReset },
		{ "Altirra_KMKJZFirmware", ATTestAltirraKMKJZFirmware },
		{ "Altirra_KMKJZFirmwareReload", ATTestAltirraKMKJZFirmwareReload },
		{ "Altirra_KMKJZFirmwareSave", ATTestAltirraKMKJZFirmwareSave },
		{ "Altirra_KMKJZNoIndicators", ATTestAltirraKMKJZNoIndicators },
		{ "Altirra_KMKJZWriteProtectGPIO", ATTestAltirraKMKJZWriteProtectGPIO },
		{ "Altirra_KMKJZCPU", ATTestAltirraKMKJZCPU },
		{ "Altirra_KMKJZIRQEnableById", ATTestAltirraKMKJZIRQEnableById },
		{ "Altirra_KMKJZIRQRegisterByRevision", ATTestAltirraKMKJZIRQRegisterByRevision },
		{ "Altirra_KMKJZIRQEnableDisable", ATTestAltirraKMKJZIRQEnableDisable },
		{ "Altirra_KMKJZIRQWarmReset", ATTestAltirraKMKJZIRQWarmReset },
		{ "Altirra_KMKJZIRQStatusAllIds", ATTestAltirraKMKJZIRQStatusAllIds },
		{ "Altirra_KMKJZIRQOtherOwnerSurvives", ATTestAltirraKMKJZIRQOtherOwnerSurvives },
		{ "Altirra_KMKJZRevisionButtons", ATTestAltirraKMKJZRevisionButtons },
		{ "Altirra_KMKJZCovoxRevisionAndLifecycle", ATTestAltirraKMKJZCovoxRevisionAndLifecycle },
		{ "Altirra_KMKJZCovoxMonoOutput", ATTestAltirraKMKJZCovoxMonoOutput },
		{ "Altirra_KMKJZCovoxRevisionSwitchNoDuplicate", ATTestAltirraKMKJZCovoxRevisionSwitchNoDuplicate },
		{ "Altirra_KMKJZLiveCoreServices", ATTestAltirraKMKJZLiveCoreServices },
		{ "Altirra_KMKJZCartridgeRebind", ATTestAltirraKMKJZCartridgeRebind },
		{ "Altirra_KMKJZDirectDestruction", ATTestAltirraKMKJZDirectDestruction },
		{ "Altirra_KMKJZIRQMaskAndSticky", ATTestAltirraKMKJZIRQMaskAndSticky },
		{ "Altirra_KMKJZNoIRQOnLegacy", ATTestAltirraKMKJZNoIRQOnLegacy },
		{ "Altirra_KMKJZCovoxAudioRebind", ATTestAltirraKMKJZCovoxAudioRebind },
		{ "Altirra_KMKJZCovoxResetAndGating", ATTestAltirraKMKJZCovoxResetAndGating },
		{ "Altirra_SIDEInterfaces", ATTestAltirraSIDEInterfaces },
		{ "Altirra_SIDE3FactorySettings", ATTestAltirraSIDE3FactorySettings },
		{ "Altirra_SIDE3RegisterBanks", ATTestAltirraSIDE3RegisterBanks },
		{ "Altirra_SIDE3RAMBanking", ATTestAltirraSIDE3RAMBanking },
		{ "Altirra_SIDE3RAMAperture", ATTestAltirraSIDE3RAMAperture },
		{ "Altirra_SIDE3MemoryDMA", ATTestAltirraSIDE3MemoryDMA },
		{ "Altirra_SIDE3SDRead", ATTestAltirraSIDE3SDRead },
		{ "Altirra_SIDE3SDWrite", ATTestAltirraSIDE3SDWrite },
		{ "Altirra_SIDE3RTC", ATTestAltirraSIDE3RTC },
		{ "Altirra_SIDE3Snapshot", ATTestAltirraSIDE3Snapshot },
		{ "Altirra_SIDE3CPU", ATTestAltirraSIDE3CPU },
		{ "Altirra_SIDE3EightMegabyteRAM", ATTestAltirraSIDE3EightMegabyteRAM },
		{ "Altirra_SIDE3FlashBanking", ATTestAltirraSIDE3FlashBanking },
		{ "Altirra_SIDE3SDMultiple", ATTestAltirraSIDE3SDMultiple },
		{ "Altirra_SIDE3SDReadOnly", ATTestAltirraSIDE3SDReadOnly },
		{ "Altirra_SIDE3SDReadDMA", ATTestAltirraSIDE3SDReadDMA },
		{ "Altirra_SIDE3SnapshotDMA", ATTestAltirraSIDE3SnapshotDMA },
		{ "Altirra_SIDE3RTCProfile", ATTestAltirraSIDE3RTCProfile },
		{ "Altirra_SIDE3FullMachine", ATTestAltirraSIDE3FullMachine },
		{ "Altirra_MidiOutputVoiceMessages", ATTestAltirraMidiOutputVoiceMessages },
		{ "Altirra_MidiOutputRunningStatusRealtime", ATTestAltirraMidiOutputRunningStatusRealtime },
		{ "Altirra_MidiOutputSystemCommon", ATTestAltirraMidiOutputSystemCommon },
		{ "Altirra_MidiOutputSysEx", ATTestAltirraMidiOutputSysEx },
		{ "Altirra_MidiOutputBaudAndReset", ATTestAltirraMidiOutputBaudAndReset },
		{ "Altirra_MidiMateFactoryAndBus", ATTestAltirraMidiMateFactoryAndBus },
		{ "Altirra_MidiMateMotorGateAndBaud", ATTestAltirraMidiMateMotorGateAndBaud },
		{ "Altirra_MidiMateDetachAndRemoval", ATTestAltirraMidiMateDetachAndRemoval },
		{ "Altirra_MidiMateReceiveThroughPokey", ATTestAltirraMidiMateReceiveThroughPokey },
		{ "Altirra_MidiMateRemovalWithPendingRead", ATTestAltirraMidiMateRemovalWithPendingRead },
		{ "Altirra_MidiMateTransmitThroughPokey", ATTestAltirraMidiMateTransmitThroughPokey },
		{ "Altirra_SIDERTCCallbackManager", ATTestAltirraSIDERTCCallbackManager },
		{ "Altirra_SIDEIdentity", ATTestAltirraSIDEIdentity },
		{ "Altirra_SIDEEmptyBus", ATTestAltirraSIDEEmptyBus },
		{ "Altirra_SIDEChildren", ATTestAltirraSIDEChildren },
		{ "Altirra_SIDEOwnership", ATTestAltirraSIDEOwnership },
		{ "Altirra_SIDEReadWrite", ATTestAltirraSIDEReadWrite },
		{ "Altirra_SIDEMultiSector", ATTestAltirraSIDEMultiSector },
		{ "Altirra_SIDEReadOnly", ATTestAltirraSIDEReadOnly },
		{ "Altirra_SIDEWordPIO", ATTestAltirraSIDEWordPIO },
		{ "Altirra_SIDEDebugPeek", ATTestAltirraSIDEDebugPeek },
		{ "Altirra_SIDEResetAliases", ATTestAltirraSIDEResetAliases },
		{ "Altirra_SIDEIDEDisable", ATTestAltirraSIDEIDEDisable },
		{ "Altirra_SIDEHotRemoval", ATTestAltirraSIDEHotRemoval },
		{ "Altirra_SIDEColdReset", ATTestAltirraSIDEColdReset },
		{ "Altirra_SIDECPU", ATTestAltirraSIDECPU },
		{ "Altirra_SIDEInitIdempotent", ATTestAltirraSIDEInitIdempotent },
		{ "Altirra_SIDEUninitialized", ATTestAltirraSIDEUninitialized },
		{ "Altirra_SIDEMissingServices", ATTestAltirraSIDEMissingServices },
		{ "Altirra_SIDERestart", ATTestAltirraSIDERestart },
		{ "Altirra_SIDECartridgeRebind", ATTestAltirraSIDECartridgeRebind },
		{ "Altirra_SIDEInitialCCTLGate", ATTestAltirraSIDEInitialCCTLGate },
		{ "Altirra_SIDEDirectDestruction", ATTestAltirraSIDEDirectDestruction },
		{ "Altirra_SIDESDXBanks", ATTestAltirraSIDESDXBanks },
		{ "Altirra_SIDETopBanks", ATTestAltirraSIDETopBanks },
		{ "Altirra_SIDE16KBanks", ATTestAltirraSIDE16KBanks },
		{ "Altirra_SIDEBankPriority", ATTestAltirraSIDEBankPriority },
		{ "Altirra_SIDESwitchSense", ATTestAltirraSIDESwitchSense },
		{ "Altirra_SIDEButtons", ATTestAltirraSIDEButtons },
		{ "Altirra_SIDECartridgeGates", ATTestAltirraSIDECartridgeGates },
		{ "Altirra_SIDEFlashID", ATTestAltirraSIDEFlashID },
		{ "Altirra_SIDEFlashProgram", ATTestAltirraSIDEFlashProgram },
		{ "Altirra_SIDEFlashEraseDebug", ATTestAltirraSIDEFlashEraseDebug },
		{ "Altirra_SIDEFlashReset", ATTestAltirraSIDEFlashReset },
		{ "Altirra_SIDEFirmware", ATTestAltirraSIDEFirmware },
		{ "Altirra_SIDEFirmwareSave", ATTestAltirraSIDEFirmwareSave },
		{ "Altirra_SIDENoIndicators", ATTestAltirraSIDENoIndicators },
		{ "Altirra_SIDERegisterDecode", ATTestAltirraSIDERegisterDecode },
		{ "Altirra_SIDERTCSerial", ATTestAltirraSIDERTCSerial },
		{ "Altirra_SIDERTCRange", ATTestAltirraSIDERTCRange },
		{ "Altirra_SIDERTCAbort", ATTestAltirraSIDERTCAbort },
		{ "Altirra_SIDERTCProfile", ATTestAltirraSIDERTCProfile },
		{ "Altirra_SIDERTCInitialNVRAM", ATTestAltirraSIDERTCInitialNVRAM },
		{ "Altirra_SIDERTCReset", ATTestAltirraSIDERTCReset },
		{ "Altirra_SIDERTCRestart", ATTestAltirraSIDERTCRestart },
		{ "Altirra_SIDEDiagnostics", ATTestAltirraSIDEDiagnostics },
		{ "Altirra_SIDEStateBanks", ATTestAltirraSIDEStateBanks },
		{ "Altirra_SIDEStateRead", ATTestAltirraSIDEStateRead },
		{ "Altirra_SIDEStateWrite", ATTestAltirraSIDEStateWrite },
		{ "Altirra_SIDEStateControl", ATTestAltirraSIDEStateControl },
		{ "Altirra_SIDEStateRemoved", ATTestAltirraSIDEStateRemoved },
		{ "Altirra_SIDEStateDefault", ATTestAltirraSIDEStateDefault },
		{ "Altirra_SIDEStatePersistentStorage", ATTestAltirraSIDEStatePersistentStorage },
		{ "Altirra_SIDEStatePhysicalSwitch", ATTestAltirraSIDEStatePhysicalSwitch },
		{ "Altirra_SIDEStateCartGates", ATTestAltirraSIDEStateCartGates },
		{ "Altirra_MyIDEInterfaces", ATTestAltirraMyIDEInterfaces },
		{ "Altirra_MyIDEFactorySettings", ATTestAltirraMyIDEFactorySettings },
		{ "Altirra_MyIDEMappings", ATTestAltirraMyIDEMappings },
		{ "Altirra_MyIDEChildren", ATTestAltirraMyIDEChildren },
		{ "Altirra_MyIDEOwnership", ATTestAltirraMyIDEOwnership },
		{ "Altirra_MyIDEReadWrite", ATTestAltirraMyIDEReadWrite },
		{ "Altirra_MyIDEMultiSector", ATTestAltirraMyIDEMultiSector },
		{ "Altirra_MyIDEMasterSlave", ATTestAltirraMyIDEMasterSlave },
		{ "Altirra_MyIDESlaveOnly", ATTestAltirraMyIDESlaveOnly },
		{ "Altirra_MyIDEReadOnly", ATTestAltirraMyIDEReadOnly },
		{ "Altirra_MyIDEWordPIO", ATTestAltirraMyIDEWordPIO },
		{ "Altirra_MyIDEDebugPeek", ATTestAltirraMyIDEDebugPeek },
		{ "Altirra_MyIDELegacyDecode", ATTestAltirraMyIDELegacyDecode },
		{ "Altirra_MyIDECPLDDataWindow", ATTestAltirraMyIDECPLDDataWindow },
		{ "Altirra_MyIDECFPowerSequence", ATTestAltirraMyIDECFPowerSequence },
		{ "Altirra_MyIDEEmptyPowerLatches", ATTestAltirraMyIDEEmptyPowerLatches },
		{ "Altirra_MyIDEHotRemoval", ATTestAltirraMyIDEHotRemoval },
		{ "Altirra_MyIDEColdReset", ATTestAltirraMyIDEColdReset },
		{ "Altirra_MyIDEInitIdempotent", ATTestAltirraMyIDEInitIdempotent },
		{ "Altirra_MyIDEUninitialized", ATTestAltirraMyIDEUninitialized },
		{ "Altirra_MyIDEMissingServices", ATTestAltirraMyIDEMissingServices },
		{ "Altirra_MyIDERestart", ATTestAltirraMyIDERestart },
		{ "Altirra_MyIDECartridgeRebind", ATTestAltirraMyIDECartridgeRebind },
		{ "Altirra_MyIDEDirectDestruction", ATTestAltirraMyIDEDirectDestruction },
		{ "Altirra_MyIDEROMBanks", ATTestAltirraMyIDEROMBanks },
		{ "Altirra_MyIDERAMBanks", ATTestAltirraMyIDERAMBanks },
		{ "Altirra_MyIDERAMReadOnly", ATTestAltirraMyIDERAMReadOnly },
		{ "Altirra_MyIDEWindowDisable", ATTestAltirraMyIDEWindowDisable },
		{ "Altirra_MyIDEKeyholeRAM", ATTestAltirraMyIDEKeyholeRAM },
		{ "Altirra_MyIDEKeyholeModes", ATTestAltirraMyIDEKeyholeModes },
		{ "Altirra_MyIDECartridgeGates", ATTestAltirraMyIDECartridgeGates },
		{ "Altirra_MyIDEFlashID", ATTestAltirraMyIDEFlashID },
		{ "Altirra_MyIDEFlashProgram", ATTestAltirraMyIDEFlashProgram },
		{ "Altirra_MyIDEFlashDebugPoll", ATTestAltirraMyIDEFlashDebugPoll },
		{ "Altirra_MyIDEFlashReset", ATTestAltirraMyIDEFlashReset },
		{ "Altirra_MyIDEFirmware", ATTestAltirraMyIDEFirmware },
		{ "Altirra_MyIDEFirmwareSave", ATTestAltirraMyIDEFirmwareSave },
		{ "Altirra_MyIDENoIndicators", ATTestAltirraMyIDENoIndicators },
		{ "Altirra_MyIDEStateRAM", ATTestAltirraMyIDEStateRAM },
		{ "Altirra_MyIDEStateRead", ATTestAltirraMyIDEStateRead },
		{ "Altirra_MyIDEStateWrite", ATTestAltirraMyIDEStateWrite },
		{ "Altirra_MyIDEStateSlave", ATTestAltirraMyIDEStateSlave },
		{ "Altirra_MyIDEStateCFLatches", ATTestAltirraMyIDEStateCFLatches },
		{ "Altirra_MyIDEStateAltRegisters", ATTestAltirraMyIDEStateAltRegisters },
		{ "Altirra_MyIDEStateDefault", ATTestAltirraMyIDEStateDefault },
		{ "Altirra_MyIDEStateFlashPersistence", ATTestAltirraMyIDEStateFlashPersistence },
		{ "Altirra_MyIDECPU", ATTestAltirraMyIDECPU },
		{ "Altirra_MyIDEStateInvalidPage", ATTestAltirraMyIDEStateInvalidPage },
		{ "Altirra_MyIDEStateCartGates", ATTestAltirraMyIDEStateCartGates },
		{ "Altirra_SoundBoardInterfaces", ATTestAltirraSoundBoardInterfaces },
		{ "Altirra_SoundBoardClockRebind", ATTestAltirraSoundBoardClockRebind },
		{ "Altirra_SoundBoardClockRequired", ATTestAltirraSoundBoardClockRequired },
		{ "Altirra_SoundBoardAudioRAMWrap", ATTestAltirraSoundBoardAudioRAMWrap },
		{ "Altirra_SoundBoardIRQPartialSample", ATTestAltirraSoundBoardIRQPartialSample },
		{ "Altirra_SoundBoardFactorySettings", ATTestAltirraSoundBoardFactorySettings },
		{ "Altirra_SoundBoardIdentity", ATTestAltirraSoundBoardIdentity },
		{ "Altirra_SoundBoardMappings", ATTestAltirraSoundBoardMappings },
		{ "Altirra_SoundBoardDisabledMapping", ATTestAltirraSoundBoardDisabledMapping },
		{ "Altirra_SoundBoardU1MBMapping", ATTestAltirraSoundBoardU1MBMapping },
		{ "Altirra_SoundBoardV2U1MB", ATTestAltirraSoundBoardV2U1MB },
		{ "Altirra_SoundBoardSRAM", ATTestAltirraSoundBoardSRAM },
		{ "Altirra_SoundBoardWarmColdReset", ATTestAltirraSoundBoardWarmColdReset },
		{ "Altirra_SoundBoardRegistersV2", ATTestAltirraSoundBoardRegistersV2 },
		{ "Altirra_SoundBoardChannelCount", ATTestAltirraSoundBoardChannelCount },
		{ "Altirra_SoundBoardVersionRAM", ATTestAltirraSoundBoardVersionRAM },
		{ "Altirra_SoundBoardMultiplier", ATTestAltirraSoundBoardMultiplier },
		{ "Altirra_SoundBoardAccumulatorWrap", ATTestAltirraSoundBoardAccumulatorWrap },
		{ "Altirra_SoundBoardSignedDivision", ATTestAltirraSoundBoardSignedDivision },
		{ "Altirra_SoundBoardUnsignedDivision", ATTestAltirraSoundBoardUnsignedDivision },
		{ "Altirra_SoundBoardLegacyMultiplierAbsent", ATTestAltirraSoundBoardLegacyMultiplierAbsent },
		{ "Altirra_SoundBoardInitIdempotent", ATTestAltirraSoundBoardInitIdempotent },
		{ "Altirra_SoundBoardUninitialized", ATTestAltirraSoundBoardUninitialized },
		{ "Altirra_SoundBoardMissingServices", ATTestAltirraSoundBoardMissingServices },
		{ "Altirra_SoundBoardAudioRebind", ATTestAltirraSoundBoardAudioRebind },
		{ "Altirra_SoundBoardMemoryRebind", ATTestAltirraSoundBoardMemoryRebind },
		{ "Altirra_SoundBoardServicesIdempotent", ATTestAltirraSoundBoardServicesIdempotent },
		{ "Altirra_SoundBoardReinitialize", ATTestAltirraSoundBoardReinitialize },
		{ "Altirra_SoundBoardDirectDestruction", ATTestAltirraSoundBoardDirectDestruction },
		{ "Altirra_SoundBoardAudioBoundary", ATTestAltirraSoundBoardAudioBoundary },
		{ "Altirra_SoundBoardAudioPan", ATTestAltirraSoundBoardAudioPan },
		{ "Altirra_SoundBoardAudioWaveform", ATTestAltirraSoundBoardAudioWaveform },
		{ "Altirra_SoundBoardAudioRenderedSteps", ATTestAltirraSoundBoardAudioRenderedSteps },
		{ "Altirra_SoundBoardAudioSegmented", ATTestAltirraSoundBoardAudioSegmented },
		{ "Altirra_SoundBoardAudioSigned", ATTestAltirraSoundBoardAudioSigned },
		{ "Altirra_SoundBoardAudioMutedPhase", ATTestAltirraSoundBoardAudioMutedPhase },
		{ "Altirra_SoundBoardAudioRepeat", ATTestAltirraSoundBoardAudioRepeat },
		{ "Altirra_SoundBoardAudioOffset", ATTestAltirraSoundBoardAudioOffset },
		{ "Altirra_SoundBoardAudioOneShot", ATTestAltirraSoundBoardAudioOneShot },
		{ "Altirra_SoundBoardAudioOneSample", ATTestAltirraSoundBoardAudioOneSample },
		{ "Altirra_SoundBoardAudioChannelRates", ATTestAltirraSoundBoardAudioChannelRates },
		{ "Altirra_SoundBoardAudioLiveCount", ATTestAltirraSoundBoardAudioLiveCount },
		{ "Altirra_SoundBoardAudioSum", ATTestAltirraSoundBoardAudioSum },
		{ "Altirra_SoundBoardAudioWrap", ATTestAltirraSoundBoardAudioWrap },
		{ "Altirra_SoundBoardIRQBoundary", ATTestAltirraSoundBoardIRQBoundary },
		{ "Altirra_SoundBoardIRQAcknowledge", ATTestAltirraSoundBoardIRQAcknowledge },
		{ "Altirra_SoundBoardIRQSticky", ATTestAltirraSoundBoardIRQSticky },
		{ "Altirra_SoundBoardIRQChannelRates", ATTestAltirraSoundBoardIRQChannelRates },
		{ "Altirra_SoundBoardIRQDoubleLength", ATTestAltirraSoundBoardIRQDoubleLength },
		{ "Altirra_SoundBoardIRQOffset", ATTestAltirraSoundBoardIRQOffset },
		{ "Altirra_SoundBoardIRQRetime", ATTestAltirraSoundBoardIRQRetime },
		{ "Altirra_SoundBoardIRQInactive", ATTestAltirraSoundBoardIRQInactive },
		{ "Altirra_SoundBoardIRQReset", ATTestAltirraSoundBoardIRQReset },
		{ "Altirra_SoundBoardIRQCoreChange", ATTestAltirraSoundBoardIRQCoreChange },
		{ "Altirra_SoundBoardIRQOwnership", ATTestAltirraSoundBoardIRQOwnership },
		{ "Altirra_SoundBoardIRQLongDeadline", ATTestAltirraSoundBoardIRQLongDeadline },
		{ "Altirra_SoundBoardIRQCPU", ATTestAltirraSoundBoardIRQCPU },
		{ "Altirra_RS232Interfaces", ATTestAltirraRS232Interfaces },
		{ "Altirra_RS232FactorySettings", ATTestAltirraRS232FactorySettings },
		{ "Altirra_RS232Firmware", ATTestAltirraRS232Firmware },
		{ "Altirra_RS232CIORegistration", ATTestAltirraRS232CIORegistration },
		{ "Altirra_RS232ChannelIsolation", ATTestAltirraRS232ChannelIsolation },
		{ "Altirra_RS232CIOBackpressure", ATTestAltirraRS232CIOBackpressure },
		{ "Altirra_RS232CIOLFBackpressure", ATTestAltirraRS232CIOLFBackpressure },
		{ "Altirra_RS232CIOInputTranslation", ATTestAltirraRS232CIOInputTranslation },
		{ "Altirra_RS232CIOOutputTranslation", ATTestAltirraRS232CIOOutputTranslation },
		{ "Altirra_RS232CIOParity", ATTestAltirraRS232CIOParity },
		{ "Altirra_RS232CIOInputParity", ATTestAltirraRS232CIOInputParity },
		{ "Altirra_RS232CIOBaudRates", ATTestAltirraRS232CIOBaudRates },
		{ "Altirra_RS232ExtendedBaud", ATTestAltirraRS232ExtendedBaud },
		{ "Altirra_RS232CIOUnthrottled", ATTestAltirraRS232CIOUnthrottled },
		{ "Altirra_RS232CIOInputBuffer", ATTestAltirraRS232CIOInputBuffer },
		{ "Altirra_RS232CIOStatus", ATTestAltirraRS232CIOStatus },
		{ "Altirra_RS232CIOFraming", ATTestAltirraRS232CIOFraming },
		{ "Altirra_RS232CIOControl", ATTestAltirraRS232CIOControl },
		{ "Altirra_RS232CIOMonitoredLines", ATTestAltirraRS232CIOMonitoredLines },
		{ "Altirra_RS232CIOAuxRestore", ATTestAltirraRS232CIOAuxRestore },
		{ "Altirra_RS232CIOBreak", ATTestAltirraRS232CIOBreak },
		{ "Altirra_RS232CIOReset", ATTestAltirraRS232CIOReset },
		{ "Altirra_RS232InitIdempotent", ATTestAltirraRS232InitIdempotent },
		{ "Altirra_RS232Reinitialize", ATTestAltirraRS232Reinitialize },
		{ "Altirra_RS232Detach", ATTestAltirraRS232Detach },
		{ "Altirra_RS232Uninitialized", ATTestAltirraRS232Uninitialized },
		{ "Altirra_RS232MissingServices", ATTestAltirraRS232MissingServices },
		{ "Altirra_RS232ServiceRebind", ATTestAltirraRS232ServiceRebind },
		{ "Altirra_RS232DirectDestruction", ATTestAltirraRS232DirectDestruction },
		{ "Altirra_RS232EmulationLevels", ATTestAltirraRS232EmulationLevels },
		{ "Altirra_RS232SIOPoll", ATTestAltirraRS232SIOPoll },
		{ "Altirra_RS232SIOPollInterrupted", ATTestAltirraRS232SIOPollInterrupted },
		{ "Altirra_RS232SIOFirmwareDownload", ATTestAltirraRS232SIOFirmwareDownload },
		{ "Altirra_RS232SIOStub", ATTestAltirraRS232SIOStub },
		{ "Altirra_RS232SIODiskBoot", ATTestAltirraRS232SIODiskBoot },
		{ "Altirra_RS232SIOHandlerBus", ATTestAltirraRS232SIOHandlerBus },
		{ "Altirra_RS232SIOStatusAndControl", ATTestAltirraRS232SIOStatusAndControl },
		{ "Altirra_RS232SIOStreamMetadata", ATTestAltirraRS232SIOStreamMetadata },
		{ "Altirra_RS232SIOStreamTransmit", ATTestAltirraRS232SIOStreamTransmit },
		{ "Altirra_RS232SIOStreamReceive", ATTestAltirraRS232SIOStreamReceive },
		{ "Altirra_RS232SIOStreamCancel", ATTestAltirraRS232SIOStreamCancel },
		{ "Altirra_RS232SIOZeroClock", ATTestAltirraRS232SIOZeroClock },
		{ "Altirra_RS232SIOFormatLimits", ATTestAltirraRS232SIOFormatLimits },
		{ "Altirra_RS232SIOBlockWrite", ATTestAltirraRS232SIOBlockWrite },
		{ "Altirra_RS232SIOBlockChecksum", ATTestAltirraRS232SIOBlockChecksum },
		{ "Altirra_RS232SIOBlockAccelerated", ATTestAltirraRS232SIOBlockAccelerated },
		{ "Altirra_RS232SIOBlockCompletion", ATTestAltirraRS232SIOBlockCompletion },
		{ "Altirra_RS232SIOBlockReset", ATTestAltirraRS232SIOBlockReset },
		{ "Altirra_RS232SIOBlockLimits", ATTestAltirraRS232SIOBlockLimits },
		{ "Altirra_RS232SIOFramingStatus", ATTestAltirraRS232SIOFramingStatus },
		{ "Altirra_RS232Printer", ATTestAltirraRS232Printer },
		{ "Altirra_RS232PrinterStatus", ATTestAltirraRS232PrinterStatus },
		{ "Altirra_RS232PrinterChecksum", ATTestAltirraRS232PrinterChecksum },
		{ "Altirra_RS232PrinterFallback", ATTestAltirraRS232PrinterFallback },
		{ "Altirra_RS232PrinterAfterModeChange", ATTestAltirraRS232PrinterAfterModeChange },
		{ "Altirra_RS232PrinterTruncated", ATTestAltirraRS232PrinterTruncated },
		{ "Altirra_RS232PrinterMissingService", ATTestAltirraRS232PrinterMissingService },
		{ "Altirra_RS232NetworkCIOReceive", ATTestAltirraRS232NetworkCIOReceive },
		{ "Altirra_RS232NetworkCIOTransmit", ATTestAltirraRS232NetworkCIOTransmit },
		{ "Altirra_RS232NetworkSIOReceive", ATTestAltirraRS232NetworkSIOReceive },
		{ "Altirra_RS232NetworkSIOTransmit", ATTestAltirraRS232NetworkSIOTransmit },
		{ "Altirra_RS232NetworkDTR", ATTestAltirraRS232NetworkDTR },
		{ "Altirra_RS232NetworkReset", ATTestAltirraRS232NetworkReset },
		{ "Altirra_RS232NetworkQueuedShutdown", ATTestAltirraRS232NetworkQueuedShutdown },
		{ "Altirra_RS232NetworkOutgoing", ATTestAltirraRS232NetworkOutgoing },
		{ "Altirra_RS232NetworkModeSwitch", ATTestAltirraRS232NetworkModeSwitch },
		{ "Altirra_SX212Interfaces", ATTestAltirraSX212Interfaces },
		{ "Altirra_SX212FactorySettings", ATTestAltirraSX212FactorySettings },
		{ "Altirra_SX212EmulationLevels", ATTestAltirraSX212EmulationLevels },
		{ "Altirra_SX212CIORegistration", ATTestAltirraSX212CIORegistration },
		{ "Altirra_SX212CIOOpenPermissions", ATTestAltirraSX212CIOOpenPermissions },
		{ "Altirra_SX212CIOConcurrent", ATTestAltirraSX212CIOConcurrent },
		{ "Altirra_SX212CIOBackpressure", ATTestAltirraSX212CIOBackpressure },
		{ "Altirra_SX212CIOBreak", ATTestAltirraSX212CIOBreak },
		{ "Altirra_SX212CIOReset", ATTestAltirraSX212CIOReset },
		{ "Altirra_SX212CIOLFReopen", ATTestAltirraSX212CIOLFReopen },
		{ "Altirra_SX212Reinitialize", ATTestAltirraSX212Reinitialize },
		{ "Altirra_SX212InitIdempotent", ATTestAltirraSX212InitIdempotent },
		{ "Altirra_SX212Uninitialized", ATTestAltirraSX212Uninitialized },
		{ "Altirra_SX212MissingServices", ATTestAltirraSX212MissingServices },
		{ "Altirra_SX212DirectDestruction", ATTestAltirraSX212DirectDestruction },
		{ "Altirra_SX212CIORebind", ATTestAltirraSX212CIORebind },
		{ "Altirra_SX212SIOEcho", ATTestAltirraSX212SIOEcho },
		{ "Altirra_SX212SIORateBounds", ATTestAltirraSX212SIORateBounds },
		{ "Altirra_SX212SIOMotor", ATTestAltirraSX212SIOMotor },
		{ "Altirra_SX212SIOInitialMotor", ATTestAltirraSX212SIOInitialMotor },
		{ "Altirra_SX212SIOSpeedLine", ATTestAltirraSX212SIOSpeedLine },
		{ "Altirra_SX212SIOCommandLine", ATTestAltirraSX212SIOCommandLine },
		{ "Altirra_SX212SIOModeIsolation", ATTestAltirraSX212SIOModeIsolation },
		{ "Altirra_SX212SIORebind", ATTestAltirraSX212SIORebind },
		{ "Altirra_MPP1000EInterfaces", ATTestAltirraMPP1000EInterfaces },
		{ "Altirra_MPP1000EFactorySettings", ATTestAltirraMPP1000EFactorySettings },
		{ "Altirra_MPP1000ESettings", ATTestAltirraMPP1000ESettings },
		{ "Altirra_MPP1000EIdlePins", ATTestAltirraMPP1000EIdlePins },
		{ "Altirra_MPP1000EUninitialized", ATTestAltirraMPP1000EUninitialized },
		{ "Altirra_MPP1000EMissingServices", ATTestAltirraMPP1000EMissingServices },
		{ "Altirra_MPP1000EPortRelease", ATTestAltirraMPP1000EPortRelease },
		{ "Altirra_MPP1000EDirectDestruction", ATTestAltirraMPP1000EDirectDestruction },
		{ "Altirra_MPP1000ENetworkReceive", ATTestAltirraMPP1000ENetworkReceive },
		{ "Altirra_MPP1000ENetworkTransmit", ATTestAltirraMPP1000ENetworkTransmit },
		{ "Altirra_MPP1000ENetworkBadStop", ATTestAltirraMPP1000ENetworkBadStop },
		{ "Altirra_MPP1000ENetworkFalseStart", ATTestAltirraMPP1000ENetworkFalseStart },
		{ "Altirra_MPP1000ENetworkStartBoundary", ATTestAltirraMPP1000ENetworkStartBoundary },
		{ "Altirra_MPP1000ENetworkClockRate", ATTestAltirraMPP1000ENetworkClockRate },
		{ "Altirra_MPP1000ENetworkInitialHook", ATTestAltirraMPP1000ENetworkInitialHook },
		{ "Altirra_MPP1000ENetworkColdResetHook", ATTestAltirraMPP1000ENetworkColdResetHook },
		{ "Altirra_MPP1000ENetworkReinitialize", ATTestAltirraMPP1000ENetworkReinitialize },
		{ "Altirra_MPP1000ENetworkInitIdempotent", ATTestAltirraMPP1000ENetworkInitIdempotent },
		{ "Altirra_MPP1000ENetworkResetTransmit", ATTestAltirraMPP1000ENetworkResetTransmit },
		{ "Altirra_MPP1000ENetworkResetReceive", ATTestAltirraMPP1000ENetworkResetReceive },
		{ "Altirra_MPP1000ENetworkRing", ATTestAltirraMPP1000ENetworkRing },
		{ "Altirra_MPP1000ENetworkHangup", ATTestAltirraMPP1000ENetworkHangup },
		{ "Altirra_MPP1000ENetworkQueuedShutdown", ATTestAltirraMPP1000ENetworkQueuedShutdown },
		{ "Altirra_MPP1000ENetworkPulseDial", ATTestAltirraMPP1000ENetworkPulseDial },
		{ "Altirra_PocketModemInterfaces", ATTestAltirraPocketModemInterfaces },
		{ "Altirra_PocketModemFactorySettings", ATTestAltirraPocketModemFactorySettings },
		{ "Altirra_PocketModemSettings", ATTestAltirraPocketModemSettings },
		{ "Altirra_PocketModemInitialLines", ATTestAltirraPocketModemInitialLines },
		{ "Altirra_PocketModemUninitialized", ATTestAltirraPocketModemUninitialized },
		{ "Altirra_PocketModemMissingServices", ATTestAltirraPocketModemMissingServices },
		{ "Altirra_PocketModemReinitialize", ATTestAltirraPocketModemReinitialize },
		{ "Altirra_PocketModemDirectDestruction", ATTestAltirraPocketModemDirectDestruction },
		{ "Altirra_PocketModemSchedulerOwnership", ATTestAltirraPocketModemSchedulerOwnership },
		{ "Altirra_PocketModemNetworkReceive", ATTestAltirraPocketModemNetworkReceive },
		{ "Altirra_PocketModemNetworkTransmit", ATTestAltirraPocketModemNetworkTransmit },
		{ "Altirra_PocketModemNetworkBaudRates", ATTestAltirraPocketModemNetworkBaudRates },
		{ "Altirra_PocketModemNetworkRateBounds", ATTestAltirraPocketModemNetworkRateBounds },
		{ "Altirra_PocketModemNetworkModes", ATTestAltirraPocketModemNetworkModes },
		{ "Altirra_PocketModemNetworkModeTiming", ATTestAltirraPocketModemNetworkModeTiming },
		{ "Altirra_PocketModemNetworkPartialMode", ATTestAltirraPocketModemNetworkPartialMode },
		{ "Altirra_PocketModemNetworkReceiveGate", ATTestAltirraPocketModemNetworkReceiveGate },
		{ "Altirra_PocketModemNetworkColdReset", ATTestAltirraPocketModemNetworkColdReset },
		{ "Altirra_PocketModemNetworkRing", ATTestAltirraPocketModemNetworkRing },
		{ "Altirra_PocketModemNetworkPulseDial", ATTestAltirraPocketModemNetworkPulseDial },
		{ "Altirra_PocketModemNetworkInitIdempotent", ATTestAltirraPocketModemNetworkInitIdempotent },
		{ "Altirra_PocketModemNetworkInitialAnswerMode", ATTestAltirraPocketModemNetworkInitialAnswerMode },
		{ "Altirra_PocketModemNetworkSIOIdempotent", ATTestAltirraPocketModemNetworkSIOIdempotent },
		{ "Altirra_PocketModemNetworkPulseDeadline", ATTestAltirraPocketModemNetworkPulseDeadline },
		{ "Altirra_PocketModemNetworkHangupCancelsDial", ATTestAltirraPocketModemNetworkHangupCancelsDial },
		{ "Altirra_PocketModemNetworkRingSchedulerOwnership", ATTestAltirraPocketModemNetworkRingSchedulerOwnership },
		{ "Altirra_PocketModemNetworkQueuedShutdown", ATTestAltirraPocketModemNetworkQueuedShutdown },
		{ "Altirra_Modem1030Interfaces", ATTestAltirraModem1030Interfaces },
		{ "Altirra_Modem1030FactorySettings", ATTestAltirraModem1030FactorySettings },
		{ "Altirra_Modem1030Firmware", ATTestAltirraModem1030Firmware },
		{ "Altirra_Modem1030FirmwareTruncated", ATTestAltirraModem1030FirmwareTruncated },
		{ "Altirra_Modem1030CIORegistration", ATTestAltirraModem1030CIORegistration },
		{ "Altirra_Modem1030CIOOpenState", ATTestAltirraModem1030CIOOpenState },
		{ "Altirra_Modem1030CIOBufferCounters", ATTestAltirraModem1030CIOBufferCounters },
		{ "Altirra_Modem1030CIOLoopback", ATTestAltirraModem1030CIOLoopback },
		{ "Altirra_Modem1030CIOInputTranslation", ATTestAltirraModem1030CIOInputTranslation },
		{ "Altirra_Modem1030CIOBinary", ATTestAltirraModem1030CIOBinary },
		{ "Altirra_Modem1030CIOInputParity", ATTestAltirraModem1030CIOInputParity },
		{ "Altirra_Modem1030CIOOutputParity", ATTestAltirraModem1030CIOOutputParity },
		{ "Altirra_Modem1030CIOBackpressure", ATTestAltirraModem1030CIOBackpressure },
		{ "Altirra_Modem1030CIOLFBackpressure", ATTestAltirraModem1030CIOLFBackpressure },
		{ "Altirra_Modem1030CIOOverflow", ATTestAltirraModem1030CIOOverflow },
		{ "Altirra_Modem1030CIOIllegalCommand", ATTestAltirraModem1030CIOIllegalCommand },
		{ "Altirra_Modem1030CIOReopen", ATTestAltirraModem1030CIOReopen },
		{ "Altirra_Modem1030CIOBreak", ATTestAltirraModem1030CIOBreak },
		{ "Altirra_Modem1030Reinitialize", ATTestAltirraModem1030Reinitialize },
		{ "Altirra_Modem1030SIOResume", ATTestAltirraModem1030SIOResume },
		{ "Altirra_Modem1030SIORate", ATTestAltirraModem1030SIORate },
		{ "Altirra_Modem1030SIOLoopback", ATTestAltirraModem1030SIOLoopback },
		{ "Altirra_Modem1030SIOCarrierIRQ", ATTestAltirraModem1030SIOCarrierIRQ },
		{ "Altirra_Modem1030SIOToneModes", ATTestAltirraModem1030SIOToneModes },
		{ "Altirra_Modem1030SIOColdReset", ATTestAltirraModem1030SIOColdReset },
		{ "Altirra_Modem1030EmulationLevels", ATTestAltirraModem1030EmulationLevels },
		{ "Altirra_Modem1030NetworkIncoming", ATTestAltirraModem1030NetworkIncoming },
		{ "Altirra_Modem1030CIOStatusFlags", ATTestAltirraModem1030CIOStatusFlags },
		{ "Altirra_Modem1030CIOHeavyOutput", ATTestAltirraModem1030CIOHeavyOutput },
		{ "Altirra_Modem1030CIOReset", ATTestAltirraModem1030CIOReset },
		{ "Altirra_Modem1030CIOClose", ATTestAltirraModem1030CIOClose },
		{ "Altirra_Modem1030InitIdempotent", ATTestAltirraModem1030InitIdempotent },
		{ "Altirra_Modem1030MissingServices", ATTestAltirraModem1030MissingServices },
		{ "Altirra_Modem1030DirectDestruction", ATTestAltirraModem1030DirectDestruction },
		{ "Altirra_Modem1030SIOHandlerFull", ATTestAltirraModem1030SIOHandlerFull },
		{ "Altirra_Modem1030SIOHandlerStub", ATTestAltirraModem1030SIOHandlerStub },
		{ "Altirra_Modem1030SIOModemLink", ATTestAltirraModem1030SIOModemLink },
		{ "Altirra_Modem1030SIOBootStatus", ATTestAltirraModem1030SIOBootStatus },
		{ "Altirra_Modem1030SIOBootReset", ATTestAltirraModem1030SIOBootReset },
		{ "Altirra_Modem1030SIOFirmwareMissing", ATTestAltirraModem1030SIOFirmwareMissing },
		{ "Altirra_Modem1030SIOBootstrapSuspended", ATTestAltirraModem1030SIOBootstrapSuspended },
		{ "Altirra_Modem1030SIOROMStream", ATTestAltirraModem1030SIOROMStream },
		{ "Altirra_Modem1030NetworkTransmit", ATTestAltirraModem1030NetworkTransmit },
		{ "Altirra_Modem1030NetworkCIOReceive", ATTestAltirraModem1030NetworkCIOReceive },
		{ "Altirra_Modem1030NetworkCIOTransmit", ATTestAltirraModem1030NetworkCIOTransmit },
		{ "Altirra_Modem1030NetworkPulseDial", ATTestAltirraModem1030NetworkPulseDial },
		{ "Altirra_Modem1030NetworkToneDial", ATTestAltirraModem1030NetworkToneDial },
		{ "Altirra_Modem1030NetworkAutoAnswer", ATTestAltirraModem1030NetworkAutoAnswer },
		{ "Altirra_Modem1030NetworkShutdown", ATTestAltirraModem1030NetworkShutdown },
		{ "Altirra_Modem1030CIOCarrierTimeout", ATTestAltirraModem1030CIOCarrierTimeout },
		{ "Altirra_Modem1030ServiceRebind", ATTestAltirraModem1030ServiceRebind },
		{ "Altirra_Modem1030NetworkCloseCancelsWait", ATTestAltirraModem1030NetworkCloseCancelsWait },
		{ "Altirra_Modem1030FullNetworkReceive", ATTestAltirraModem1030FullNetworkReceive },
		{ "Altirra_Modem1030FullNetworkTransmit", ATTestAltirraModem1030FullNetworkTransmit },
		{ "Altirra_Modem1030FullNetworkBadStop", ATTestAltirraModem1030FullNetworkBadStop },
		{ "Altirra_Modem1030FullNetworkShortStart", ATTestAltirraModem1030FullNetworkShortStart },
		{ "Altirra_Modem1030FullNetworkHangup", ATTestAltirraModem1030FullNetworkHangup },
		{ "Altirra_Modem1030FullNetworkQueuedShutdown", ATTestAltirraModem1030FullNetworkQueuedShutdown },
		{ "Altirra_Modem1030FullNetworkPulseDial", ATTestAltirraModem1030FullNetworkPulseDial },
		{ "Altirra_Modem1030FullNetworkColdReset", ATTestAltirraModem1030FullNetworkColdReset },
		{ "Altirra_Modem1030FullInterfaces", ATTestAltirraModem1030FullInterfaces },
		{ "Altirra_Modem1030FullFirmwareMap", ATTestAltirraModem1030FullFirmwareMap },
		{ "Altirra_Modem1030FullFirmwareStable", ATTestAltirraModem1030FullFirmwareStable },
		{ "Altirra_Modem1030FullFirmwareMissing", ATTestAltirraModem1030FullFirmwareMissing },
		{ "Altirra_Modem1030FullFirmwareTruncated", ATTestAltirraModem1030FullFirmwareTruncated },
		{ "Altirra_Modem1030FullExternalFirmware", ATTestAltirraModem1030FullExternalFirmware },
		{ "Altirra_Modem1030FullCPU", ATTestAltirraModem1030FullCPU },
		{ "Altirra_Modem1030FullProgramBanks", ATTestAltirraModem1030FullProgramBanks },
		{ "Altirra_Modem1030FullExternalROMBanks", ATTestAltirraModem1030FullExternalROMBanks },
		{ "Altirra_Modem1030Full835ExternalBus", ATTestAltirraModem1030Full835ExternalBus },
		{ "Altirra_Modem1030FullLoopback", ATTestAltirraModem1030FullLoopback },
		{ "Altirra_Modem1030FullReadyPin", ATTestAltirraModem1030FullReadyPin },
		{ "Altirra_Modem1030FullAudioGate", ATTestAltirraModem1030FullAudioGate },
		{ "Altirra_Modem1030FullSettings", ATTestAltirraModem1030FullSettings },
		{ "Altirra_Modem1030FullHostReset", ATTestAltirraModem1030FullHostReset },
		{ "Altirra_Modem1030FullHistory", ATTestAltirraModem1030FullHistory },
		{ "Altirra_Modem1030FullStep", ATTestAltirraModem1030FullStep },
		{ "Altirra_Modem1030FullShutdown", ATTestAltirraModem1030FullShutdown },
		{ "Altirra_Modem1030FullRestart", ATTestAltirraModem1030FullRestart },
		{ "Altirra_Modem1030FullSIOIdle", ATTestAltirraModem1030FullSIOIdle },
		{ "Altirra_Modem1030FullSIOReceive", ATTestAltirraModem1030FullSIOReceive },
		{ "Altirra_Modem1030FullSIOTruncate", ATTestAltirraModem1030FullSIOTruncate },
		{ "Altirra_Modem1030FullSIOReset", ATTestAltirraModem1030FullSIOReset },
		{ "Altirra_Modem1030FullSIOTransmit", ATTestAltirraModem1030FullSIOTransmit },
		{ "Altirra_Modem1030FullSIOFraming", ATTestAltirraModem1030FullSIOFraming },
		{ "Altirra_Modem1030Full835DataPin", ATTestAltirraModem1030Full835DataPin },
		{ "Altirra_Modem1030FullCommandPin", ATTestAltirraModem1030FullCommandPin },
		{ "Altirra_Modem1030FullCommandInitial", ATTestAltirraModem1030FullCommandInitial },
		{ "Altirra_Modem1030FullCommandIRQ", ATTestAltirraModem1030FullCommandIRQ },
		{ "Altirra_Modem1030FullSIOControl", ATTestAltirraModem1030FullSIOControl },
		{ "Altirra_1450Interfaces", ATTestAltirra1450Interfaces },
		{ "Altirra_1450PBI", ATTestAltirra1450PBI },
		{ "Altirra_1450Firmware", ATTestAltirra1450Firmware },
		{ "Altirra_1450HandlerMissing", ATTestAltirra1450HandlerMissing },
		{ "Altirra_1450HandlerUnavailable", ATTestAltirra1450HandlerUnavailable },
		{ "Altirra_1450HandlerTruncated", ATTestAltirra1450HandlerTruncated },
		{ "Altirra_1450HandlerSignature", ATTestAltirra1450HandlerSignature },
		{ "Altirra_1450ControllerMissing", ATTestAltirra1450ControllerMissing },
		{ "Altirra_1450ControllerInvalid", ATTestAltirra1450ControllerInvalid },
		{ "Altirra_1450ControllerTruncated", ATTestAltirra1450ControllerTruncated },
		{ "Altirra_1450Post", ATTestAltirra1450Post },
		{ "Altirra_1450Status", ATTestAltirra1450Status },
		{ "Altirra_1450ReadSector", ATTestAltirra1450ReadSector },
		{ "Altirra_1450ReadAbsent", ATTestAltirra1450ReadAbsent },
		{ "Altirra_1450ReadOutOfRange", ATTestAltirra1450ReadOutOfRange },
		{ "Altirra_1450ReadZero", ATTestAltirra1450ReadZero },
		{ "Altirra_1450WriteSector", ATTestAltirra1450WriteSector },
		{ "Altirra_1450WriteProtected", ATTestAltirra1450WriteProtected },
		{ "Altirra_1450DataChecksum", ATTestAltirra1450DataChecksum },
		{ "Altirra_1450CommandChecksum", ATTestAltirra1450CommandChecksum },
		{ "Altirra_1450UnsupportedCommand", ATTestAltirra1450UnsupportedCommand },
		{ "Altirra_1450UnitSelection", ATTestAltirra1450UnitSelection },
		{ "Altirra_1450Attention", ATTestAltirra1450Attention },
		{ "Altirra_1450ReceiveTimeout", ATTestAltirra1450ReceiveTimeout },
		{ "Altirra_1450TransmitTiming", ATTestAltirra1450TransmitTiming },
		{ "Altirra_1450ReceiveTiming", ATTestAltirra1450ReceiveTiming },
		{ "Altirra_1450MotorTimeout", ATTestAltirra1450MotorTimeout },
		{ "Altirra_1450Format", ATTestAltirra1450Format },
		{ "Altirra_1450ResetTransfer", ATTestAltirra1450ResetTransfer },
		{ "Altirra_1450Shutdown", ATTestAltirra1450Shutdown },
		{ "Altirra_1400XLInterfaces", ATTestAltirra1400XLInterfaces },
		{ "Altirra_1400XLSettings", ATTestAltirra1400XLSettings },
		{ "Altirra_1400XLFirmwareBanks", ATTestAltirra1400XLFirmwareBanks },
		{ "Altirra_1400XLFirmwareReadOnly", ATTestAltirra1400XLFirmwareReadOnly },
		{ "Altirra_1400XLFirmwareMissing", ATTestAltirra1400XLFirmwareMissing },
		{ "Altirra_1400XLFirmwareReload", ATTestAltirra1400XLFirmwareReload },
		{ "Altirra_1400XLFirmwareInvalid", ATTestAltirra1400XLFirmwareInvalid },
		{ "Altirra_1400XLFirmwareUnavailable", ATTestAltirra1400XLFirmwareUnavailable },
		{ "Altirra_1400XLFirmwareTruncated", ATTestAltirra1400XLFirmwareTruncated },
		{ "Altirra_1400XLSelection", ATTestAltirra1400XLSelection },
		{ "Altirra_1400XLPreselected", ATTestAltirra1400XLPreselected },
		{ "Altirra_1400XLVotraxDelays", ATTestAltirra1400XLVotraxDelays },
		{ "Altirra_1400XLVotraxLatch", ATTestAltirra1400XLVotraxLatch },
		{ "Altirra_1400XLVotraxRestrobe", ATTestAltirra1400XLVotraxRestrobe },
		{ "Altirra_1400XLVotraxEnablePending", ATTestAltirra1400XLVotraxEnablePending },
		{ "Altirra_1400XLVotraxDisable", ATTestAltirra1400XLVotraxDisable },
		{ "Altirra_1400XLVotraxStatus", ATTestAltirra1400XLVotraxStatus },
		{ "Altirra_1400XLVotraxWriteMirrors", ATTestAltirra1400XLVotraxWriteMirrors },
		{ "Altirra_1400XLRegisterDecode", ATTestAltirra1400XLRegisterDecode },
		{ "Altirra_1400XLAddressBounds", ATTestAltirra1400XLAddressBounds },
		{ "Altirra_1400XLDiskAttention", ATTestAltirra1400XLDiskAttention },
		{ "Altirra_1400XLAudioGates", ATTestAltirra1400XLAudioGates },
		{ "Altirra_1400XLDialTone", ATTestAltirra1400XLDialTone },
		{ "Altirra_1400XLACIARegisters", ATTestAltirra1400XLACIARegisters },
		{ "Altirra_1400XLACIATransmitIRQ", ATTestAltirra1400XLACIATransmitIRQ },
		{ "Altirra_1400XLCombinedIRQ", ATTestAltirra1400XLCombinedIRQ },
		{ "Altirra_1400XLWarmReset", ATTestAltirra1400XLWarmReset },
		{ "Altirra_1400XLResetPhoneme", ATTestAltirra1400XLResetPhoneme },
		{ "Altirra_1400XLShutdownPending", ATTestAltirra1400XLShutdownPending },
		{ "Altirra_1400XLShutdownAsserted", ATTestAltirra1400XLShutdownAsserted },
		{ "Altirra_1400XLCPU", ATTestAltirra1400XLCPU },
		{ "Altirra_ModemTCPOutboundTransfer", ATTestAltirraModemTCPOutboundTransfer },
		{ "Altirra_Modem1030Audio", ATTestAltirraModem1030Audio },
		{ "Altirra_Modem1030AudioRebind", ATTestAltirraModem1030AudioRebind },
		{ "Altirra_ModemInitIdempotent", ATTestAltirraModemInitIdempotent },
		{ "Altirra_ModemFactoryServices", ATTestAltirraModemFactoryServices },
		{ "Altirra_ModemNetworkBinaryTransfer", ATTestAltirraModemNetworkBinaryTransfer },
		{ "Altirra_ModemNetworkBaudBanners", ATTestAltirraModemNetworkBaudBanners },
		{ "Altirra_ModemNetworkNumericBanner", ATTestAltirraModemNetworkNumericBanner },
		{ "Altirra_ModemNetworkIPCommand", ATTestAltirraModemNetworkIPCommand },
		{ "Altirra_ModemNetworkOutboundDisabled", ATTestAltirraModemNetworkOutboundDisabled },
		{ "Altirra_ModemNetworkRefusal", ATTestAltirraModemNetworkRefusal },
		{ "Altirra_ModemNetworkEscapeAndResume", ATTestAltirraModemNetworkEscapeAndResume },
		{ "Altirra_ModemNetworkInterruptedEscape", ATTestAltirraModemNetworkInterruptedEscape },
		{ "Altirra_ModemNetworkDTRHangup", ATTestAltirraModemNetworkDTRHangup },
		{ "Altirra_ModemNetworkIncomingAnswer", ATTestAltirraModemNetworkIncomingAnswer },
		{ "Altirra_ModemNetworkInitialRingDuration", ATTestAltirraModemNetworkInitialRingDuration },
		{ "Altirra_ModemNetworkAutoAnswerDTR", ATTestAltirraModemNetworkAutoAnswerDTR },
		{ "Altirra_ModemNetworkIncomingIPv6", ATTestAltirraModemNetworkIncomingIPv6 },
		{ "Altirra_ModemNetworkDrainOnClose", ATTestAltirraModemNetworkDrainOnClose },
		{ "Altirra_ModemNetworkQueuedShutdown", ATTestAltirraModemNetworkQueuedShutdown },
		{ "Altirra_ModemNetworkReadReadyOwner", ATTestAltirraModemNetworkReadReadyOwner },
		{ "Altirra_ModemNetworkReadReadyShutdown", ATTestAltirraModemNetworkReadReadyShutdown },
		{ "Altirra_ModemNetworkListenBeforeInit", ATTestAltirraModemNetworkListenBeforeInit },
		{ "Altirra_ModemNetworkListenerRebind", ATTestAltirraModemNetworkListenerRebind },
		{ "Altirra_ModemNetworkResumeQueuedRead", ATTestAltirraModemNetworkResumeQueuedRead },
		{ "Altirra_ModemNetwork1030EarlyRead", ATTestAltirraModemNetwork1030EarlyRead },
		{ "Altirra_ModemNetwork1030Pulse", ATTestAltirraModemNetwork1030Pulse },
		{ "Altirra_ModemNetwork1030AnswerCancelsDial", ATTestAltirraModemNetwork1030AnswerCancelsDial },
		{ "Altirra_ModemNetwork1030Tone", ATTestAltirraModemNetwork1030Tone },
		{ "Altirra_ModemNetworkFullHandshake", ATTestAltirraModemNetworkFullHandshake },
		{ "Devices_ModemSoundDeferredToneChange", ATTestDevicesModemSoundDeferredToneChange },
		{ "Altirra_ModemRegisters", ATTestAltirraModemRegisters },
		{ "Altirra_ModemInterfaces", ATTestAltirraModemInterfaces },
		{ "Altirra_ModemSettings", ATTestAltirraModemSettings },
		{ "Altirra_ModemSettingsClamp", ATTestAltirraModemSettingsClamp },
		{ "Altirra_ModemAttention", ATTestAltirraModemAttention },
		{ "Altirra_ModemCommandDeadline", ATTestAltirraModemCommandDeadline },
		{ "Altirra_ModemEchoAndEditing", ATTestAltirraModemEchoAndEditing },
		{ "Altirra_ModemQuietAndNumeric", ATTestAltirraModemQuietAndNumeric },
		{ "Altirra_ModemErrors", ATTestAltirraModemErrors },
		{ "Altirra_ModemRegisterQueries", ATTestAltirraModemRegisterQueries },
		{ "Altirra_ModemRegisterWrites", ATTestAltirraModemRegisterWrites },
		{ "Altirra_ModemRegisterFormatting", ATTestAltirraModemRegisterFormatting },
		{ "Altirra_ModemInvalidRegisterValues", ATTestAltirraModemInvalidRegisterValues },
		{ "Altirra_ModemNumericOverflow", ATTestAltirraModemNumericOverflow },
		{ "Altirra_ModemCommandCapacity", ATTestAltirraModemCommandCapacity },
		{ "Altirra_ModemRepeatCommand", ATTestAltirraModemRepeatCommand },
		{ "Altirra_ModemSavedProfile", ATTestAltirraModemSavedProfile },
		{ "Altirra_ModemProfileReport", ATTestAltirraModemProfileReport },
		{ "Altirra_ModemColdReset", ATTestAltirraModemColdReset },
		{ "Altirra_ModemWarmReset", ATTestAltirraModemWarmReset },
		{ "Altirra_ModemCommandTimeout", ATTestAltirraModemCommandTimeout },
		{ "Altirra_ModemCarrierControl", ATTestAltirraModemCarrierControl },
		{ "Altirra_ModemRTSFlowControl", ATTestAltirraModemRTSFlowControl },
		{ "Altirra_ModemFlush", ATTestAltirraModemFlush },
		{ "Altirra_ModemReadReady", ATTestAltirraModemReadReady },
		{ "Altirra_ModemFraming", ATTestAltirraModemFraming },
		{ "Altirra_ModemSX212", ATTestAltirraModemSX212 },
		{ "Altirra_Modem1030", ATTestAltirraModem1030 },
		{ "Altirra_ModemLifecycle", ATTestAltirraModemLifecycle },
		{ "Altirra_ModemReinitialize", ATTestAltirraModemReinitialize },
		{ "Altirra_ModemDiagnostics", ATTestAltirraModemDiagnostics },
		{ "Emulation_PhonePulseDigits", ATTestEmulationPhonePulseDigits },
		{ "Devices_ModemSoundDialAndRing", ATTestDevicesModemSoundDialAndRing },
		{ "Devices_ModemSoundKeypad", ATTestDevicesModemSoundKeypad },
		{ "Devices_ModemSoundSingleTones", ATTestDevicesModemSoundSingleTones },
		{ "Devices_ModemSoundTrainingAndStop1", ATTestDevicesModemSoundTrainingAndStop1 },
		{ "Devices_ModemSoundSecondaryReplacement", ATTestDevicesModemSoundSecondaryReplacement },
		{ "Devices_ModemSoundSpeakerAndPhase", ATTestDevicesModemSoundSpeakerAndPhase },
		{ "Devices_ModemSoundReset", ATTestDevicesModemSoundReset },
		{ "Devices_ModemSoundShutdown", ATTestDevicesModemSoundShutdown },
		{ "Devices_ModemSoundRebind", ATTestDevicesModemSoundRebind },
		{ "Devices_ModemSoundDetach", ATTestDevicesModemSoundDetach },
		{ "Devices_ModemSoundDestruction", ATTestDevicesModemSoundDestruction },
		{ "Devices_ModemSoundHookAndRelay", ATTestDevicesModemSoundHookAndRelay },
		{ "Devices_ModemSoundMixBus", ATTestDevicesModemSoundMixBus },
		{ "Devices_ModemSoundInvalidKey", ATTestDevicesModemSoundInvalidKey },
		{ "Devices_ModemSoundDataModes", ATTestDevicesModemSoundDataModes },
		{ "Devices_ModemSoundDataChunking", ATTestDevicesModemSoundDataChunking },
		{ "Devices_ModemSoundDataStereo", ATTestDevicesModemSoundDataStereo },
		{ "Devices_ModemSoundDataSkippedWindow", ATTestDevicesModemSoundDataSkippedWindow },
		{ "Devices_ModemSoundUnscrambledPhase", ATTestDevicesModemSoundUnscrambledPhase },
		{ "Emulation_PhonePulseNumberAndDeadline", ATTestEmulationPhonePulseNumberAndDeadline },
		{ "Emulation_PhonePulseInvalidDigit", ATTestEmulationPhonePulseInvalidDigit },
		{ "Emulation_PhonePulseCallbackIndependentValidation", ATTestEmulationPhonePulseCallbackIndependentValidation },
		{ "Emulation_PhonePulseGlitch", ATTestEmulationPhonePulseGlitch },
		{ "Emulation_PhonePulseGlitchDuringNumber", ATTestEmulationPhonePulseGlitchDuringNumber },
		{ "Emulation_PhonePulseFirstPickup", ATTestEmulationPhonePulseFirstPickup },
		{ "Emulation_PhonePulseRate", ATTestEmulationPhonePulseRate },
		{ "Emulation_PhonePulseHangup", ATTestEmulationPhonePulseHangup },
		{ "Emulation_PhonePulseNumberLimit", ATTestEmulationPhonePulseNumberLimit },
		{ "Emulation_PhonePulseResetAndShutdown", ATTestEmulationPhonePulseResetAndShutdown },
		{ "Emulation_PhonePulseReinitialize", ATTestEmulationPhonePulseReinitialize },
		{ "Emulation_PhonePulseClockWrap", ATTestEmulationPhonePulseClockWrap },
		{ "Emulation_PhoneToneKeypad", ATTestEmulationPhoneToneKeypad },
		{ "Emulation_PhoneToneNumberAndDeadline", ATTestEmulationPhoneToneNumberAndDeadline },
		{ "Emulation_PhoneTonePoundTerminates", ATTestEmulationPhoneTonePoundTerminates },
		{ "Emulation_PhoneToneAfterDial", ATTestEmulationPhoneToneAfterDial },
		{ "Emulation_PhoneToneNoiseRejection", ATTestEmulationPhoneToneNoiseRejection },
		{ "Emulation_PhoneToneShortAndHeld", ATTestEmulationPhoneToneShortAndHeld },
		{ "Emulation_PhoneToneRepeatedDigit", ATTestEmulationPhoneToneRepeatedDigit },
		{ "Emulation_PhoneToneNoGap", ATTestEmulationPhoneToneNoGap },
		{ "Emulation_PhoneToneChunking", ATTestEmulationPhoneToneChunking },
		{ "Emulation_PhoneToneNumberLimit", ATTestEmulationPhoneToneNumberLimit },
		{ "Emulation_PhoneToneDisablePreservesTimeout", ATTestEmulationPhoneToneDisablePreservesTimeout },
		{ "Emulation_PhoneToneResetAndHistory", ATTestEmulationPhoneToneResetAndHistory },
		{ "Emulation_PhoneToneReinitialize", ATTestEmulationPhoneToneReinitialize },
		{ "Emulation_PhoneToneDestruction", ATTestEmulationPhoneToneDestruction },
		{ "Emulation_PhoneToneCallbackReset", ATTestEmulationPhoneToneCallbackReset },
		{ "Emulation_PhoneToneUninitialized", ATTestEmulationPhoneToneUninitialized },
		{ "Altirra_ModemTCPOutboundFailure", ATTestAltirraModemTCPOutboundFailure },
		{ "Altirra_ModemTCPInboundPeerAddress", ATTestAltirraModemTCPInboundPeerAddress },
		{ "Altirra_ModemTCPReadBufferBackpressure", ATTestAltirraModemTCPReadBufferBackpressure },
		{ "Altirra_ModemTCPTelnetWriteCapacity", ATTestAltirraModemTCPTelnetWriteCapacity },
		{ "Altirra_ModemTCPTelnetNegotiation", ATTestAltirraModemTCPTelnetNegotiation },
		{ "Altirra_ModemTCPTelnetEscapingAndCRLF", ATTestAltirraModemTCPTelnetEscapingAndCRLF },
		{ "Altirra_ModemTCPConfigAndShutdown", ATTestAltirraModemTCPConfigAndShutdown },
		{ "Altirra_ModemTCPIACBoundary", ATTestAltirraModemTCPIACBoundary },
		{ "Altirra_ModemTCPNVTBoundary", ATTestAltirraModemTCPNVTBoundary },
		{ "Altirra_ModemTCPCRLFBoundary", ATTestAltirraModemTCPCRLFBoundary },
		{ "Altirra_ModemTCPDrainOnClose", ATTestAltirraModemTCPDrainOnClose },
		{ "Altirra_ModemTCPReinitialize", ATTestAltirraModemTCPReinitialize },
		{ "Altirra_ModemTCPListenerShutdown", ATTestAltirraModemTCPListenerShutdown },
		{ "Altirra_ModemTCPATASCII", ATTestAltirraModemTCPATASCII },
		{ "Altirra_ModemTCPBinaryMode", ATTestAltirraModemTCPBinaryMode },
		{ "Altirra_ModemTCPListenTelnet", ATTestAltirraModemTCPListenTelnet },
		{ "Altirra_ModemTCPUnknownOptions", ATTestAltirraModemTCPUnknownOptions },
		{ "Altirra_ModemTCPConfigDuringSubnegotiation", ATTestAltirraModemTCPConfigDuringSubnegotiation },
		{ "Altirra_ModemTCPUrgentData", ATTestAltirraModemTCPUrgentData },
		{ "Altirra_ModemTCPInboundIPv6", ATTestAltirraModemTCPInboundIPv6 },
		{ "Altirra_ModemTCPListenConflict", ATTestAltirraModemTCPListenConflict },
		{ "Altirra_ModemTCPLogging", ATTestAltirraModemTCPLogging },
		{ "Altirra_ModemTCPLocalhostLookup", ATTestAltirraModemTCPLocalhostLookup },
		{ "Altirra_ModemTCPListenerRestart", ATTestAltirraModemTCPListenerRestart },
		{ "Emulation_V3021Init", ATTestEmulationV3021Init },
		{ "Emulation_V3021Constructor", ATTestEmulationV3021Constructor },
		{ "Emulation_V3021Storage", ATTestEmulationV3021Storage },
		{ "Emulation_V3021AddressAndData", ATTestEmulationV3021AddressAndData },
		{ "Emulation_V3021BitOrder", ATTestEmulationV3021BitOrder },
		{ "Emulation_V3021Reserved", ATTestEmulationV3021Reserved },
		{ "Emulation_V3021DebugRead", ATTestEmulationV3021DebugRead },
		{ "Emulation_V3021PartialAddress", ATTestEmulationV3021PartialAddress },
		{ "Emulation_V3021PartialWrite", ATTestEmulationV3021PartialWrite },
		{ "Emulation_V3021EightReadSync", ATTestEmulationV3021EightReadSync },
		{ "Emulation_V3021DebugPartialAddress", ATTestEmulationV3021DebugPartialAddress },
		{ "Emulation_V3021Calendar", ATTestEmulationV3021Calendar },
		{ "Emulation_V3021CalendarLatch", ATTestEmulationV3021CalendarLatch },
		{ "Emulation_V3021Weekdays", ATTestEmulationV3021Weekdays },
		{ "Emulation_V3021YearBoundary", ATTestEmulationV3021YearBoundary },
		{ "Emulation_V3021ChangedFlags", ATTestEmulationV3021ChangedFlags },
		{ "Emulation_V3021Shadow", ATTestEmulationV3021Shadow },
		{ "Emulation_V3021ShadowWrites", ATTestEmulationV3021ShadowWrites },
		{ "Emulation_V3021TimeSetLock", ATTestEmulationV3021TimeSetLock },
		{ "Emulation_V3021CommandBoundary", ATTestEmulationV3021CommandBoundary },
		{ "Emulation_V3021SaveDoesNotAdvance", ATTestEmulationV3021SaveDoesNotAdvance },
		{ "Emulation_V3021HostClock", ATTestEmulationV3021HostClock },
		{ "Emulation_DS1305Init", ATTestEmulationDS1305Init },
		{ "Emulation_DS1305Storage", ATTestEmulationDS1305Storage },
		{ "Emulation_DS1305UserRAM", ATTestEmulationDS1305UserRAM },
		{ "Emulation_DS1305BitOrder", ATTestEmulationDS1305BitOrder },
		{ "Emulation_DS1305Burst", ATTestEmulationDS1305Burst },
		{ "Emulation_DS1305RAMWrap", ATTestEmulationDS1305RAMWrap },
		{ "Emulation_DS1305ClockWrap", ATTestEmulationDS1305ClockWrap },
		{ "Emulation_DS1305Disabled", ATTestEmulationDS1305Disabled },
		{ "Emulation_DS1305AddressAbort", ATTestEmulationDS1305AddressAbort },
		{ "Emulation_DS1305DataAbort", ATTestEmulationDS1305DataAbort },
		{ "Emulation_DS1305NoClockEdge", ATTestEmulationDS1305NoClockEdge },
		{ "Emulation_DS1305ReadLine", ATTestEmulationDS1305ReadLine },
		{ "Emulation_DS1305Clock24", ATTestEmulationDS1305Clock24 },
		{ "Emulation_DS1305Clock12", ATTestEmulationDS1305Clock12 },
		{ "Emulation_DS1305Calendar", ATTestEmulationDS1305Calendar },
		{ "Emulation_DS1305ClockSnapshot", ATTestEmulationDS1305ClockSnapshot },
		{ "Emulation_DS1305AlarmPreservation", ATTestEmulationDS1305AlarmPreservation },
		{ "Emulation_DS1305Registers", ATTestEmulationDS1305Registers },
		{ "Emulation_DS1305StatusReadOnly", ATTestEmulationDS1305StatusReadOnly },
		{ "Emulation_DS1305ColdReset", ATTestEmulationDS1305ColdReset },
		{ "Emulation_DS1305HostClock", ATTestEmulationDS1305HostClock },
		{ "Emulation_DS1305Diagnostics", ATTestEmulationDS1305Diagnostics },
		{ "Core_BusSignalAggregation", ATTestCoreBusSignalAggregation },
		{ "Core_BusSignalReconnect", ATTestCoreBusSignalReconnect },
		{ "Core_BusSignalLifetime", ATTestCoreBusSignalLifetime },
		{ "Core_BusSignalShutdown", ATTestCoreBusSignalShutdown },
		{ "Core_VirtualStorageLoadSave", ATTestCoreVirtualStorageLoadSave },
		{ "Core_VirtualStorageShutdown", ATTestCoreVirtualStorageShutdown },
		{ "Core_VirtualStorageReinitialize", ATTestCoreVirtualStorageReinitialize },
		{ "Altirra_RapidusClock40MHz", ATTestAltirraRapidusClock40MHz },
		{ "Altirra_RapidusDestruction", ATTestAltirraRapidusDestruction },
		{ "Altirra_RapidusCPUAbort", ATTestAltirraRapidusCPUAbort },
		{ "Altirra_RapidusFlashColdReset", ATTestAltirraRapidusFlashColdReset },
		{ "Altirra_RapidusFirmwareEEPROM", ATTestAltirraRapidusFirmwareEEPROM },
		{ "Altirra_RapidusFirmwareConfig", ATTestAltirraRapidusFirmwareConfig },
		{ "Altirra_RapidusInterfaces", ATTestAltirraRapidusInterfaces },
		{ "Altirra_RapidusMappedRange", ATTestAltirraRapidusMappedRange },
		{ "Altirra_RapidusColdReset", ATTestAltirraRapidusColdReset },
		{ "Altirra_RapidusFPGAConfig", ATTestAltirraRapidusFPGAConfig },
		{ "Altirra_RapidusFPGABank", ATTestAltirraRapidusFPGABank },
		{ "Altirra_RapidusPBIFirmware", ATTestAltirraRapidusPBIFirmware },
		{ "Altirra_RapidusPBIDeselect", ATTestAltirraRapidusPBIDeselect },
		{ "Altirra_RapidusReturn6502", ATTestAltirraRapidusReturn6502 },
		{ "Altirra_RapidusPBIStatus", ATTestAltirraRapidusPBIStatus },
		{ "Altirra_RapidusFirmwareMissing", ATTestAltirraRapidusFirmwareMissing },
		{ "Altirra_RapidusFirmwareReload", ATTestAltirraRapidusFirmwareReload },
		{ "Altirra_RapidusFirmwareSave", ATTestAltirraRapidusFirmwareSave },
		{ "Altirra_RapidusDiagnostics", ATTestAltirraRapidusDiagnostics },
		{ "Altirra_RapidusShutdown", ATTestAltirraRapidusShutdown },
		{ "Altirra_RapidusUninitialized", ATTestAltirraRapidusUninitialized },
		{ "Altirra_PBIDiskInterfaces", ATTestAltirraPBIDiskInterfaces },
		{ "Altirra_PBIDiskFirmware", ATTestAltirraPBIDiskFirmware },
		{ "Altirra_PBIDiskMappedRange", ATTestAltirraPBIDiskMappedRange },
		{ "Altirra_PBIDiskStatus", ATTestAltirraPBIDiskStatus },
		{ "Altirra_PBIDiskSelection", ATTestAltirraPBIDiskSelection },
		{ "Altirra_PBIDiskControlWrites", ATTestAltirraPBIDiskControlWrites },
		{ "Altirra_PBIDiskReadOnly", ATTestAltirraPBIDiskReadOnly },
		{ "Altirra_PBIDiskReset", ATTestAltirraPBIDiskReset },
		{ "Altirra_PBIDiskMissingServices", ATTestAltirraPBIDiskMissingServices },
		{ "Altirra_PBIDiskShutdown", ATTestAltirraPBIDiskShutdown },
		{ "Altirra_PBIDiskUninitialized", ATTestAltirraPBIDiskUninitialized },
		{ "Altirra_PBIDiskInitOrder", ATTestAltirraPBIDiskInitOrder },
		{ "Altirra_PBIDiskCIOEntries", ATTestAltirraPBIDiskCIOEntries },
		{ "Altirra_PBIDiskCIOMissing", ATTestAltirraPBIDiskCIOMissing },
		{ "Altirra_PBIDiskCIOPoll", ATTestAltirraPBIDiskCIOPoll },
		{ "Altirra_PBIDiskFirmwareCIO", ATTestAltirraPBIDiskFirmwareCIO },
		{ "Altirra_PBIDiskFirmwarePoll", ATTestAltirraPBIDiskFirmwarePoll },
		{ "Altirra_PBIDiskFirmwareInit", ATTestAltirraPBIDiskFirmwareInit },
		{ "Altirra_PBIDiskFirmwareIRQ", ATTestAltirraPBIDiskFirmwareIRQ },
		{ "Altirra_PBIDiskSIOEnable", ATTestAltirraPBIDiskSIOEnable },
		{ "Altirra_PBIDiskSIORead", ATTestAltirraPBIDiskSIORead },
		{ "Altirra_PBIDiskSIOWrite", ATTestAltirraPBIDiskSIOWrite },
		{ "Altirra_PBIDiskSIOFirmware", ATTestAltirraPBIDiskSIOFirmware },
		{ "Altirra_PBIDiskSIOGuard", ATTestAltirraPBIDiskSIOGuard },
		{ "Altirra_XELCFMappedRanges", ATTestAltirraXELCFMappedRanges },
		{ "Altirra_XELCFEmptyBus", ATTestAltirraXELCFEmptyBus },
		{ "Altirra_XELCFChildren", ATTestAltirraXELCFChildren },
		{ "Altirra_XELCFOwnership", ATTestAltirraXELCFOwnership },
		{ "Altirra_XELCFReadWrite", ATTestAltirraXELCFReadWrite },
		{ "Altirra_XELCFMultiSector", ATTestAltirraXELCFMultiSector },
		{ "Altirra_XELCFReadOnly", ATTestAltirraXELCFReadOnly },
		{ "Altirra_XELCFMasterSlave", ATTestAltirraXELCFMasterSlave },
		{ "Altirra_XELCFSlaveOnly", ATTestAltirraXELCFSlaveOnly },
		{ "Altirra_XELCFDebugPeek", ATTestAltirraXELCFDebugPeek },
		{ "Altirra_XELCFResetRead", ATTestAltirraXELCFResetRead },
		{ "Altirra_XELCFResetWrite", ATTestAltirraXELCFResetWrite },
		{ "Altirra_XELCFResetSelection", ATTestAltirraXELCFResetSelection },
		{ "Altirra_XELCFSwapLatch", ATTestAltirraXELCFSwapLatch },
		{ "Altirra_XELCFSwapHeld", ATTestAltirraXELCFSwapHeld },
		{ "Altirra_XELCFCPU", ATTestAltirraXELCFCPU },
		{ "Altirra_XELCFPassThrough", ATTestAltirraXELCFPassThrough },
		{ "Altirra_XELCFShutdown", ATTestAltirraXELCFShutdown },
		{ "Altirra_XELCFUninitialized", ATTestAltirraXELCFUninitialized },
		{ "Altirra_XELCFNoIndicators", ATTestAltirraXELCFNoIndicators },
		{ "Altirra_XELCFSnapshotSelection", ATTestAltirraXELCFSnapshotSelection },
		{ "Altirra_XELCFSnapshotRead", ATTestAltirraXELCFSnapshotRead },
		{ "Altirra_XELCFSnapshotWrite", ATTestAltirraXELCFSnapshotWrite },
		{ "Altirra_XELCFSnapshotBoth", ATTestAltirraXELCFSnapshotBoth },
		{ "Altirra_XELCFSnapshotButton", ATTestAltirraXELCFSnapshotButton },
		{ "Altirra_XELCFSnapshotStatus", ATTestAltirraXELCFSnapshotStatus },
		{ "Altirra_XELCFSnapshotNull", ATTestAltirraXELCFSnapshotNull },
		{ "Altirra_IDEIdentify", ATTestAltirraIDEIdentify },
		{ "Altirra_IDEIdentifyStrings", ATTestAltirraIDEIdentifyStrings },
		{ "Altirra_IDEGeometryLarge", ATTestAltirraIDEGeometryLarge },
		{ "Altirra_IDEResetSignature", ATTestAltirraIDEResetSignature },
		{ "Altirra_IDEHardwareReset", ATTestAltirraIDEHardwareReset },
		{ "Altirra_IDESoftwareReset", ATTestAltirraIDESoftwareReset },
		{ "Altirra_IDEBusyRegisters", ATTestAltirraIDEBusyRegisters },
		{ "Altirra_IDEReadTiming", ATTestAltirraIDEReadTiming },
		{ "Altirra_IDEMasterSlave", ATTestAltirraIDEMasterSlave },
		{ "Altirra_IDEDataPeek", ATTestAltirraIDEDataPeek },
		{ "Altirra_IDEClose", ATTestAltirraIDEClose },
		{ "Altirra_IDENoIndicators", ATTestAltirraIDENoIndicators },
		{ "Altirra_IDEUninitialized", ATTestAltirraIDEUninitialized },
		{ "Altirra_IDEReadWrite", ATTestAltirraIDEReadWrite },
		{ "Altirra_IDECount256", ATTestAltirraIDECount256 },
		{ "Altirra_IDEMultiSector", ATTestAltirraIDEMultiSector },
		{ "Altirra_IDEReadOnly", ATTestAltirraIDEReadOnly },
		{ "Altirra_IDEOutOfRange", ATTestAltirraIDEOutOfRange },
		{ "Altirra_IDEReadFailure", ATTestAltirraIDEReadFailure },
		{ "Altirra_IDEWriteFailure", ATTestAltirraIDEWriteFailure },
		{ "Altirra_IDECHS", ATTestAltirraIDECHS },
		{ "Altirra_IDECHSInvalid", ATTestAltirraIDECHSInvalid },
		{ "Altirra_IDEMultipleMode", ATTestAltirraIDEMultipleMode },
		{ "Altirra_IDEFeatures", ATTestAltirraIDEFeatures },
		{ "Altirra_IDEDiagnostics", ATTestAltirraIDEDiagnostics },
		{ "Altirra_IDEDebugSectors", ATTestAltirraIDEDebugSectors },
		{ "Altirra_IDEFlushTimer", ATTestAltirraIDEFlushTimer },
		{ "Altirra_IDESnapshotRegisters", ATTestAltirraIDESnapshotRegisters },
		{ "Altirra_IDESnapshotGeometry", ATTestAltirraIDESnapshotGeometry },
		{ "Altirra_IDESnapshotReadBuffer", ATTestAltirraIDESnapshotReadBuffer },
		{ "Altirra_IDESnapshotWriteBuffer", ATTestAltirraIDESnapshotWriteBuffer },
		{ "Altirra_IDESnapshotReadOnly", ATTestAltirraIDESnapshotReadOnly },
		{ "Altirra_IDESnapshotMalformed", ATTestAltirraIDESnapshotMalformed },
		{ "Altirra_IDESnapshotReadBusy", ATTestAltirraIDESnapshotReadBusy },
		{ "Altirra_IDESnapshotWriteBusy", ATTestAltirraIDESnapshotWriteBusy },
		{ "Altirra_IDESnapshotStatus", ATTestAltirraIDESnapshotStatus },
		{ "Altirra_IDESnapshotSoftReset", ATTestAltirraIDESnapshotSoftReset },
		{ "Altirra_IDESnapshotHardwareReset", ATTestAltirraIDESnapshotHardwareReset },
		{ "Altirra_IDESnapshotNull", ATTestAltirraIDESnapshotNull },
		{ "Altirra_MIOSettings", ATTestAltirraMIOSettings },
		{ "Altirra_MIOMappedRanges", ATTestAltirraMIOMappedRanges },
		{ "Altirra_MIOFirmwareBanks", ATTestAltirraMIOFirmwareBanks },
		{ "Altirra_MIOFirmwareDecode", ATTestAltirraMIOFirmwareDecode },
		{ "Altirra_MIOFirmwareEPROM", ATTestAltirraMIOFirmwareEPROM },
		{ "Altirra_MIOFirmwareReload", ATTestAltirraMIOFirmwareReload },
		{ "Altirra_MIOFirmwareMissing", ATTestAltirraMIOFirmwareMissing },
		{ "Altirra_MIORAM", ATTestAltirraMIORAM },
		{ "Altirra_MIORAMEnable", ATTestAltirraMIORAMEnable },
		{ "Altirra_MIORAMReset", ATTestAltirraMIORAMReset },
		{ "Altirra_MIORegisterAliases", ATTestAltirraMIORegisterAliases },
		{ "Altirra_MIOPassThrough", ATTestAltirraMIOPassThrough },
		{ "Altirra_MIOCPU", ATTestAltirraMIOCPU },
		{ "Altirra_MIOShutdown", ATTestAltirraMIOShutdown },
		{ "Altirra_MIOUninitialized", ATTestAltirraMIOUninitialized },
		{ "Altirra_MIOSerialStatus", ATTestAltirraMIOSerialStatus },
		{ "Altirra_MIOSerialControls", ATTestAltirraMIOSerialControls },
		{ "Altirra_MIOSerialTX", ATTestAltirraMIOSerialTX },
		{ "Altirra_MIOSerialRX", ATTestAltirraMIOSerialRX },
		{ "Altirra_MIOSerialReadReady", ATTestAltirraMIOSerialReadReady },
		{ "Altirra_MIOSerialFrame", ATTestAltirraMIOSerialFrame },
		{ "Altirra_MIOPrinter", ATTestAltirraMIOPrinter },
		{ "Altirra_MIOPrinterFallback", ATTestAltirraMIOPrinterFallback },
		{ "Altirra_MIOPrinterIRQ", ATTestAltirraMIOPrinterIRQ },
		{ "Altirra_MIOIRQOverlap", ATTestAltirraMIOIRQOverlap },
		{ "Altirra_MIOSCSICapacity", ATTestAltirraMIOSCSICapacity },
		{ "Altirra_MIOSCSIReadWrite", ATTestAltirraMIOSCSIReadWrite },
		{ "Altirra_MIOSCSIMultiBlock", ATTestAltirraMIOSCSIMultiBlock },
		{ "Altirra_SCSIDiskMultiBlock", ATTestAltirraSCSIDiskMultiBlock },
		{ "Altirra_MIOSCSIReadOnly", ATTestAltirraMIOSCSIReadOnly },
		{ "Altirra_MIOSCSIRemove", ATTestAltirraMIOSCSIRemove },
		{ "Altirra_MIOSCSIOwnership", ATTestAltirraMIOSCSIOwnership },
		{ "Altirra_MIOSCSIReset", ATTestAltirraMIOSCSIReset },
		{ "Altirra_MIOSCSIDebugReads", ATTestAltirraMIOSCSIDebugReads },
		{ "Altirra_MIOSCSIHotDetach", ATTestAltirraMIOSCSIHotDetach },
		{ "Altirra_MIOSCSIDeferredHandshake", ATTestAltirraMIOSCSIDeferredHandshake },
		{ "Altirra_MIOSnapshotMemory", ATTestAltirraMIOSnapshotMemory },
		{ "Altirra_MIOSnapshotROM", ATTestAltirraMIOSnapshotROM },
		{ "Altirra_MIOSnapshotRAMEnable", ATTestAltirraMIOSnapshotRAMEnable },
		{ "Altirra_MIOSnapshotTX", ATTestAltirraMIOSnapshotTX },
		{ "Altirra_MIOSnapshotRX", ATTestAltirraMIOSnapshotRX },
		{ "Altirra_MIOSnapshotPrinterIRQ", ATTestAltirraMIOSnapshotPrinterIRQ },
		{ "Altirra_MIOSnapshotPrinterLatch", ATTestAltirraMIOSnapshotPrinterLatch },
		{ "Altirra_MIOSnapshotSerialInputs", ATTestAltirraMIOSnapshotSerialInputs },
		{ "Altirra_MIOSnapshotSCSIRecovery", ATTestAltirraMIOSnapshotSCSIRecovery },
		{ "Altirra_MIOSnapshotNull", ATTestAltirraMIOSnapshotNull },
		{ "Altirra_BlackBoxSettings", ATTestAltirraBlackBoxSettings },
		{ "Altirra_BlackBoxMappedRanges", ATTestAltirraBlackBoxMappedRanges },
		{ "Altirra_BlackBoxFirmwareBanks", ATTestAltirraBlackBoxFirmwareBanks },
		{ "Altirra_BlackBoxFirmwareRotation", ATTestAltirraBlackBoxFirmwareRotation },
		{ "Altirra_BlackBoxFirmwareReload", ATTestAltirraBlackBoxFirmwareReload },
		{ "Altirra_BlackBoxFirmwareMissing", ATTestAltirraBlackBoxFirmwareMissing },
		{ "Altirra_BlackBoxRAM", ATTestAltirraBlackBoxRAM },
		{ "Altirra_BlackBoxRAMLiveSettings", ATTestAltirraBlackBoxRAMLiveSettings },
		{ "Altirra_BlackBoxRAMReset", ATTestAltirraBlackBoxRAMReset },
		{ "Altirra_BlackBoxRegisterAliases", ATTestAltirraBlackBoxRegisterAliases },
		{ "Altirra_BlackBoxPassThrough", ATTestAltirraBlackBoxPassThrough },
		{ "Altirra_BlackBoxCPU", ATTestAltirraBlackBoxCPU },
		{ "Altirra_BlackBoxButtons", ATTestAltirraBlackBoxButtons },
		{ "Altirra_BlackBoxButtonOverlap", ATTestAltirraBlackBoxButtonOverlap },
		{ "Altirra_BlackBoxShutdown", ATTestAltirraBlackBoxShutdown },
		{ "Altirra_BlackBoxUninitialized", ATTestAltirraBlackBoxUninitialized },
		{ "Altirra_BlackBoxSerialStatus", ATTestAltirraBlackBoxSerialStatus },
		{ "Altirra_BlackBoxSerialControls", ATTestAltirraBlackBoxSerialControls },
		{ "Altirra_BlackBoxSerialTX", ATTestAltirraBlackBoxSerialTX },
		{ "Altirra_BlackBoxSerialRX", ATTestAltirraBlackBoxSerialRX },
		{ "Altirra_BlackBoxSerialReadReady", ATTestAltirraBlackBoxSerialReadReady },
		{ "Altirra_BlackBoxSerialFrame", ATTestAltirraBlackBoxSerialFrame },
		{ "Altirra_BlackBoxIRQOverlap", ATTestAltirraBlackBoxIRQOverlap },
		{ "Altirra_BlackBoxPrinter", ATTestAltirraBlackBoxPrinter },
		{ "Altirra_BlackBoxPrinterFallback", ATTestAltirraBlackBoxPrinterFallback },
		{ "Altirra_BlackBoxSCSICapacity", ATTestAltirraBlackBoxSCSICapacity },
		{ "Altirra_BlackBoxSCSIReadWrite", ATTestAltirraBlackBoxSCSIReadWrite },
		{ "Altirra_BlackBoxSCSIReadOnly", ATTestAltirraBlackBoxSCSIReadOnly },
		{ "Altirra_BlackBoxSCSIRemove", ATTestAltirraBlackBoxSCSIRemove },
		{ "Altirra_BlackBoxSCSIOwnership", ATTestAltirraBlackBoxSCSIOwnership },
		{ "Altirra_BlackBoxSCSIReset", ATTestAltirraBlackBoxSCSIReset },
		{ "Altirra_BlackBoxSCSIHotDetach", ATTestAltirraBlackBoxSCSIHotDetach },
		{ "Altirra_BlackBoxSCSIBlockSettings", ATTestAltirraBlackBoxSCSIBlockSettings },
		{ "Altirra_BlackBoxFloppyBridge", ATTestAltirraBlackBoxFloppyBridge },
		{ "Altirra_BlackBoxSCSILifecycle", ATTestAltirraBlackBoxSCSILifecycle },
		{ "Altirra_BlackBoxSnapshotMemory", ATTestAltirraBlackBoxSnapshotMemory },
		{ "Altirra_BlackBoxSnapshotTimer", ATTestAltirraBlackBoxSnapshotTimer },
		{ "Altirra_BlackBoxSnapshotTX", ATTestAltirraBlackBoxSnapshotTX },
		{ "Altirra_BlackBoxSnapshotRX", ATTestAltirraBlackBoxSnapshotRX },
		{ "Altirra_BlackBoxSnapshotButtons", ATTestAltirraBlackBoxSnapshotButtons },
		{ "Altirra_BlackBoxSnapshotPrinter", ATTestAltirraBlackBoxSnapshotPrinter },
		{ "Altirra_BlackBoxSnapshotSCSIRecovery", ATTestAltirraBlackBoxSnapshotSCSIRecovery },
		{ "Altirra_BlackBoxSnapshotNull", ATTestAltirraBlackBoxSnapshotNull },
		{ "Emulation_ACIA6551RegisterAliases", ATTestEmulationACIA6551RegisterAliases },
		{ "Emulation_ACIA6551Transmit", ATTestEmulationACIA6551Transmit },
		{ "Emulation_ACIA6551TransmitBuffer", ATTestEmulationACIA6551TransmitBuffer },
		{ "Emulation_ACIA6551TransmitIRQ", ATTestEmulationACIA6551TransmitIRQ },
		{ "Emulation_ACIA6551Receive", ATTestEmulationACIA6551Receive },
		{ "Emulation_ACIA6551ReceiveIRQMask", ATTestEmulationACIA6551ReceiveIRQMask },
		{ "Emulation_ACIA6551Acknowledge", ATTestEmulationACIA6551Acknowledge },
		{ "Emulation_ACIA6551Overrun", ATTestEmulationACIA6551Overrun },
		{ "Emulation_ACIA6551Framing", ATTestEmulationACIA6551Framing },
		{ "Emulation_ACIA6551BaudRates", ATTestEmulationACIA6551BaudRates },
		{ "Emulation_ACIA6551Formats", ATTestEmulationACIA6551Formats },
		{ "Emulation_ACIA6551FormatDuringFrame", ATTestEmulationACIA6551FormatDuringFrame },
		{ "Emulation_ACIA6551ControlLines", ATTestEmulationACIA6551ControlLines },
		{ "Emulation_ACIA6551DTR", ATTestEmulationACIA6551DTR },
		{ "Emulation_ACIA6551ModemLatch", ATTestEmulationACIA6551ModemLatch },
		{ "Emulation_ACIA6551ModemMask", ATTestEmulationACIA6551ModemMask },
		{ "Emulation_ACIA6551ProgramReset", ATTestEmulationACIA6551ProgramReset },
		{ "Emulation_ACIA6551ReceiveBusy", ATTestEmulationACIA6551ReceiveBusy },
		{ "Emulation_ACIA6551ReceiveQueue", ATTestEmulationACIA6551ReceiveQueue },
		{ "Emulation_ACIA6551Poll", ATTestEmulationACIA6551Poll },
		{ "Emulation_ACIA6551Shutdown", ATTestEmulationACIA6551Shutdown },
		{ "Emulation_ACIA6551CallbackReset", ATTestEmulationACIA6551CallbackReset },
		{ "Emulation_ACIA6551Loopback", ATTestEmulationACIA6551Loopback },
		{ "Emulation_ACIA6551SnapshotTX", ATTestEmulationACIA6551SnapshotTX },
		{ "Emulation_ACIA6551SnapshotRX", ATTestEmulationACIA6551SnapshotRX },
		{ "Emulation_ACIA6551SnapshotPoll", ATTestEmulationACIA6551SnapshotPoll },
		{ "Emulation_ACIA6551SnapshotPins", ATTestEmulationACIA6551SnapshotPins },
		{ "Emulation_ACIA6551CTS", ATTestEmulationACIA6551CTS },
		{ "Emulation_ACIA6551ExternalClock", ATTestEmulationACIA6551ExternalClock },
		{ "Emulation_ACIA6551Parity", ATTestEmulationACIA6551Parity },
		{ "Emulation_ACIA6551Echo", ATTestEmulationACIA6551Echo },
		{ "Emulation_ACIA6551Break", ATTestEmulationACIA6551Break },
		{ "Emulation_ACIA6551SnapshotEcho", ATTestEmulationACIA6551SnapshotEcho },
		{ "Emulation_ACIA6551SnapshotModem", ATTestEmulationACIA6551SnapshotModem },
		{ "Emulation_ACIA6551CallbackQueue", ATTestEmulationACIA6551CallbackQueue },
		{ "Emulation_ACIA6551Duplex", ATTestEmulationACIA6551Duplex },
		{ "Emulation_ACIA6551UnwiredModem", ATTestEmulationACIA6551UnwiredModem },
		{ "Emulation_VIATimer2Counter", ATTestEmulationVIATimer2Counter },
		{ "Emulation_VIATimer2Interrupt", ATTestEmulationVIATimer2Interrupt },
		{ "Emulation_VIATimer2Reload", ATTestEmulationVIATimer2Reload },
		{ "Emulation_VIATimer2Pulse", ATTestEmulationVIATimer2Pulse },
		{ "Emulation_VIATimer2PulsePins", ATTestEmulationVIATimer2PulsePins },
		{ "Emulation_VIATimer2Modes", ATTestEmulationVIATimer2Modes },
		{ "Emulation_VIATimer2InterruptOR", ATTestEmulationVIATimer2InterruptOR },
		{ "Emulation_VIATimer2Reset", ATTestEmulationVIATimer2Reset },
		{ "Emulation_VIATimer2Snapshot", ATTestEmulationVIATimer2Snapshot },
		{ "Emulation_VIATimer2SerialDivider", ATTestEmulationVIATimer2SerialDivider },
		{ "Emulation_VIATimer2DividerModes", ATTestEmulationVIATimer2DividerModes },
		{ "Emulation_VIAShiftDisabled", ATTestEmulationVIAShiftDisabled },
		{ "Emulation_VIAShiftExternalOutput", ATTestEmulationVIAShiftExternalOutput },
		{ "Emulation_VIAShiftExternalInput", ATTestEmulationVIAShiftExternalInput },
		{ "Emulation_VIAShiftExternalContinuous", ATTestEmulationVIAShiftExternalContinuous },
		{ "Emulation_VIAShiftInternalOutput", ATTestEmulationVIAShiftInternalOutput },
		{ "Emulation_VIAShiftInternalInput", ATTestEmulationVIAShiftInternalInput },
		{ "Emulation_VIAShiftSampleTiming", ATTestEmulationVIAShiftSampleTiming },
		{ "Emulation_VIAShiftReadRestart", ATTestEmulationVIAShiftReadRestart },
		{ "Emulation_VIAShiftWriteRestart", ATTestEmulationVIAShiftWriteRestart },
		{ "Emulation_VIAShiftFreeRun", ATTestEmulationVIAShiftFreeRun },
		{ "Emulation_VIAShiftPinOwnership", ATTestEmulationVIAShiftPinOwnership },
		{ "Emulation_VIAShiftCB1Interrupt", ATTestEmulationVIAShiftCB1Interrupt },
		{ "Emulation_VIAShiftLoopback", ATTestEmulationVIAShiftLoopback },
		{ "Emulation_VIAShiftTimerIRQ", ATTestEmulationVIAShiftTimerIRQ },
		{ "Emulation_VIAShiftReset", ATTestEmulationVIAShiftReset },
		{ "Emulation_VIAShiftSnapshot", ATTestEmulationVIAShiftSnapshot },
		{ "Emulation_VIAShiftPendingSample", ATTestEmulationVIAShiftPendingSample },
		{ "Emulation_VIAShiftClockChanges", ATTestEmulationVIAShiftClockChanges },
		{ "Emulation_VIAShiftDividerResume", ATTestEmulationVIAShiftDividerResume },
		{ "Emulation_VIATimer1FreeRun", ATTestEmulationVIATimer1FreeRun },
		{ "Emulation_VIAResetShutdown", ATTestEmulationVIAResetShutdown },
		{ "Emulation_VIASnapshot", ATTestEmulationVIASnapshot },
		{ "Emulation_VIATimerSnapshot", ATTestEmulationVIATimerSnapshot },
		{ "Emulation_VIAInterruptMask", ATTestEmulationVIAInterruptMask },
		{ "Altirra_BlackBoxFloppyInterfaces", ATTestAltirraBlackBoxFloppyInterfaces },
		{ "Altirra_BlackBoxFloppyFirmware", ATTestAltirraBlackBoxFloppyFirmware },
		{ "Altirra_BlackBoxFloppyCPU", ATTestAltirraBlackBoxFloppyCPU },
		{ "Altirra_BlackBoxFloppyMemory", ATTestAltirraBlackBoxFloppyMemory },
		{ "Altirra_BlackBoxFloppySettings", ATTestAltirraBlackBoxFloppySettings },
		{ "Altirra_BlackBoxFloppyMappings", ATTestAltirraBlackBoxFloppyMappings },
		{ "Altirra_BlackBoxFloppyHandshake", ATTestAltirraBlackBoxFloppyHandshake },
		{ "Altirra_BlackBoxFloppyIRQ", ATTestAltirraBlackBoxFloppyIRQ },
		{ "Altirra_BlackBoxFloppyStatus", ATTestAltirraBlackBoxFloppyStatus },
		{ "Altirra_BlackBoxFloppyRegisterAliases", ATTestAltirraBlackBoxFloppyRegisterAliases },
		{ "Altirra_BlackBoxFloppyReset", ATTestAltirraBlackBoxFloppyReset },
		{ "Altirra_BlackBoxFloppyDebug", ATTestAltirraBlackBoxFloppyDebug },
		{ "Altirra_BlackBoxFloppyShutdown", ATTestAltirraBlackBoxFloppyShutdown },
		{ "Emulation_CRTCInitReset", ATTestEmulationCRTCInitReset },
		{ "Emulation_RTCMCP7951XSRAM", ATTestEmulationRTCMCP7951XSRAM },
		{ "Emulation_RTCMCP7951XPersistence", ATTestEmulationRTCMCP7951XPersistence },
		{ "Emulation_RTCMCP7951XEEPROM", ATTestEmulationRTCMCP7951XEEPROM },
		{ "Emulation_RTCMCP7951XStatus", ATTestEmulationRTCMCP7951XStatus },
		{ "Emulation_RTCMCP7951XIDMemory", ATTestEmulationRTCMCP7951XIDMemory },
		{ "Emulation_RTCMCP7951XClock", ATTestEmulationRTCMCP7951XClock },
		{ "Emulation_CRTCRegisterMasks", ATTestEmulationCRTCRegisterMasks },
		{ "Emulation_CRTCScanRates", ATTestEmulationCRTCScanRates },
		{ "Emulation_CRTCDirtyFlags", ATTestEmulationCRTCDirtyFlags },
		{ "Emulation_CRTCDisplayInfo", ATTestEmulationCRTCDisplayInfo },
		{ "Emulation_CRTCCursorGeometry", ATTestEmulationCRTCCursorGeometry },
		{ "Emulation_CRTCCursorBlinkModes", ATTestEmulationCRTCCursorBlinkModes },
		{ "Emulation_CRTCCursorResetClearsInfo", ATTestEmulationCRTCCursorResetClearsInfo },
		{ "Emulation_CRTCCursorRasterRanges", ATTestEmulationCRTCCursorRasterRanges },
		{ "Emulation_CRTCTransparentAddress", ATTestEmulationCRTCTransparentAddress },
		{ "Emulation_CRTCVBlankBoundaries", ATTestEmulationCRTCVBlankBoundaries },
		{ "Emulation_CRTCTranspLatchBoundaries", ATTestEmulationCRTCTranspLatchBoundaries },
		{ "Emulation_RIOTPorts", ATTestEmulationRIOTPorts },
		{ "Emulation_RIOTRegisterAliases", ATTestEmulationRIOTRegisterAliases },
		{ "Emulation_RIOTTimerPrescalers", ATTestEmulationRIOTTimerPrescalers },
		{ "Emulation_RIOTCounterReads", ATTestEmulationRIOTCounterReads },
		{ "Emulation_RIOTTimerIRQ", ATTestEmulationRIOTTimerIRQ },
		{ "Emulation_RIOTEdgeIRQ", ATTestEmulationRIOTEdgeIRQ },
		{ "Emulation_RIOTEdgeDrive", ATTestEmulationRIOTEdgeDrive },
		{ "Emulation_RIOTReset", ATTestEmulationRIOTReset },
		{ "Emulation_RIOTShutdown", ATTestEmulationRIOTShutdown },
		{ "Emulation_RIOTMixedIRQ", ATTestEmulationRIOTMixedIRQ },
		{ "Altirra_Printer820Interfaces", ATTestAltirraPrinter820Interfaces },
		{ "Altirra_Printer820Firmware", ATTestAltirraPrinter820Firmware },
		{ "Altirra_Printer820CPU", ATTestAltirraPrinter820CPU },
		{ "Altirra_Printer820Memory", ATTestAltirraPrinter820Memory },
		{ "Altirra_Printer820ROMAliases", ATTestAltirraPrinter820ROMAliases },
		{ "Altirra_Printer820PrinterSpec", ATTestAltirraPrinter820PrinterSpec },
		{ "Altirra_Printer820Pins", ATTestAltirraPrinter820Pins },
		{ "Altirra_Printer820PinEdges", ATTestAltirraPrinter820PinEdges },
		{ "Altirra_Printer820PortAliases", ATTestAltirraPrinter820PortAliases },
		{ "Altirra_Printer820HeadPositions", ATTestAltirraPrinter820HeadPositions },
		{ "Altirra_Printer820MotorHold", ATTestAltirraPrinter820MotorHold },
		{ "Altirra_Printer820MotorResume", ATTestAltirraPrinter820MotorResume },
		{ "Altirra_Printer820PrintReady", ATTestAltirraPrinter820PrintReady },
		{ "Altirra_Printer820PaperFeed", ATTestAltirraPrinter820PaperFeed },
		{ "Altirra_Printer820ResetMotor", ATTestAltirraPrinter820ResetMotor },
		{ "Altirra_Printer820RIOTTimer", ATTestAltirraPrinter820RIOTTimer },
		{ "Altirra_Printer820ReceiveIdle", ATTestAltirraPrinter820ReceiveIdle },
		{ "Altirra_Printer820ReceiveBits", ATTestAltirraPrinter820ReceiveBits },
		{ "Altirra_Printer820ReceiveTruncate", ATTestAltirraPrinter820ReceiveTruncate },
		{ "Altirra_Printer820ReceiveReset", ATTestAltirraPrinter820ReceiveReset },
		{ "Altirra_Printer820ZeroRate", ATTestAltirraPrinter820ZeroRate },
		{ "Altirra_Printer820Transmit", ATTestAltirraPrinter820Transmit },
		{ "Altirra_Printer820RoundTrip", ATTestAltirraPrinter820RoundTrip },
		{ "Altirra_Printer820CommandReset", ATTestAltirraPrinter820CommandReset },
		{ "Altirra_Printer820Ready", ATTestAltirraPrinter820Ready },
		{ "Altirra_Printer820DebugHistory", ATTestAltirraPrinter820DebugHistory },
		{ "Altirra_Printer820DebugCalls", ATTestAltirraPrinter820DebugCalls },
		{ "Altirra_Printer820ResetShutdown", ATTestAltirraPrinter820ResetShutdown },
		{ "Altirra_Printer1029Interfaces", ATTestAltirraPrinter1029Interfaces },
		{ "Altirra_Printer1029Firmware", ATTestAltirraPrinter1029Firmware },
		{ "Altirra_Printer1029CPU", ATTestAltirraPrinter1029CPU },
		{ "Altirra_Printer1029ROMBanks", ATTestAltirraPrinter1029ROMBanks },
		{ "Altirra_Printer1029Memory", ATTestAltirraPrinter1029Memory },
		{ "Altirra_Printer1029Ports", ATTestAltirraPrinter1029Ports },
		{ "Altirra_Printer1029PrinterSpec", ATTestAltirraPrinter1029PrinterSpec },
		{ "Altirra_Printer1029MotionHold", ATTestAltirraPrinter1029MotionHold },
		{ "Altirra_Printer1029HeadHome", ATTestAltirraPrinter1029HeadHome },
		{ "Altirra_Printer1029RetractCancel", ATTestAltirraPrinter1029RetractCancel },
		{ "Altirra_Printer1029RetractReset", ATTestAltirraPrinter1029RetractReset },
		{ "Altirra_Printer1029DotWaveform", ATTestAltirraPrinter1029DotWaveform },
		{ "Altirra_Printer1029DotCounter", ATTestAltirraPrinter1029DotCounter },
		{ "Altirra_Printer1029DotCounterStop", ATTestAltirraPrinter1029DotCounterStop },
		{ "Altirra_Printer1029DotCounterReset", ATTestAltirraPrinter1029DotCounterReset },
		{ "Altirra_Printer1029PaperForward", ATTestAltirraPrinter1029PaperForward },
		{ "Altirra_Printer1029PaperReverse", ATTestAltirraPrinter1029PaperReverse },
		{ "Altirra_Printer1029PaperPower", ATTestAltirraPrinter1029PaperPower },
		{ "Altirra_Printer1029PinColumns", ATTestAltirraPrinter1029PinColumns },
		{ "Altirra_Printer1029PinGap", ATTestAltirraPrinter1029PinGap },
		{ "CoProc_8048State", ATTestCoProc8048State },
		{ "CoProc_8048RegisterBanks", ATTestCoProc8048RegisterBanks },
		{ "CoProc_8048CounterEdges", ATTestCoProc8048CounterEdges },
		{ "CoProc_8048CounterStop", ATTestCoProc8048CounterStop },
		{ "CoProc_8048CounterResume", ATTestCoProc8048CounterResume },
		{ "CoProc_8048CounterIRQ", ATTestCoProc8048CounterIRQ },
		{ "CoProc_8048TimerSwitch", ATTestCoProc8048TimerSwitch },
		{ "CoProc_8048Reset", ATTestCoProc8048Reset },
		{ "CoProc_8048ROMWrap", ATTestCoProc8048ROMWrap },
		{ "Altirra_Printer1025Interfaces", ATTestAltirraPrinter1025Interfaces },
		{ "Altirra_Printer1025Firmware", ATTestAltirraPrinter1025Firmware },
		{ "Altirra_Printer1025CPU", ATTestAltirraPrinter1025CPU },
		{ "Altirra_Printer1025ROMMirrors", ATTestAltirraPrinter1025ROMMirrors },
		{ "Altirra_Printer1025ExternalRAM", ATTestAltirraPrinter1025ExternalRAM },
		{ "Altirra_Printer1025Ports", ATTestAltirraPrinter1025Ports },
		{ "Altirra_Printer1025PrinterSpec", ATTestAltirraPrinter1025PrinterSpec },
		{ "Altirra_Printer1025Pins", ATTestAltirraPrinter1025Pins },
		{ "Altirra_Printer1025HeadSteps", ATTestAltirraPrinter1025HeadSteps },
		{ "Altirra_Printer1025HeadInterpolation", ATTestAltirraPrinter1025HeadInterpolation },
		{ "Altirra_Printer1025HeadHome", ATTestAltirraPrinter1025HeadHome },
		{ "Altirra_Printer1025PaperFeed", ATTestAltirraPrinter1025PaperFeed },
		{ "Altirra_Printer1025FeedWrap", ATTestAltirraPrinter1025FeedWrap },
		{ "Altirra_815Interfaces", ATTestAltirra815Interfaces },
		{ "Altirra_815Settings", ATTestAltirra815Settings },
		{ "Altirra_815Firmware", ATTestAltirra815Firmware },
		{ "Altirra_815CPU", ATTestAltirra815CPU },
		{ "Altirra_815Memory", ATTestAltirra815Memory },
		{ "Altirra_815Geometry", ATTestAltirra815Geometry },
		{ "Altirra_815DebugHistory", ATTestAltirra815DebugHistory },
		{ "Altirra_815DriveIDs", ATTestAltirra815DriveIDs },
		{ "Altirra_815Motors", ATTestAltirra815Motors },
		{ "Altirra_815Steppers", ATTestAltirra815Steppers },
		{ "Altirra_815RIOTTimers", ATTestAltirra815RIOTTimers },
		{ "Altirra_815WriteProtect", ATTestAltirra815WriteProtect },
		{ "Altirra_815SSDARegisters", ATTestAltirra815SSDARegisters },
		{ "Altirra_815ReceiveClock", ATTestAltirra815ReceiveClock },
		{ "Altirra_815FIFO", ATTestAltirra815FIFO },
		{ "Altirra_815MotorStop", ATTestAltirra815MotorStop },
		{ "Altirra_815ReadSector", ATTestAltirra815ReadSector },
		{ "Altirra_815ReadInverted", ATTestAltirra815ReadInverted },
		{ "Altirra_815WriteSector", ATTestAltirra815WriteSector },
		{ "Altirra_815WriteInverted", ATTestAltirra815WriteInverted },
		{ "Altirra_815FormatTrack", ATTestAltirra815FormatTrack },
		{ "Altirra_815FormatGeometry", ATTestAltirra815FormatGeometry },
		{ "Altirra_815FormatProtection", ATTestAltirra815FormatProtection },
		{ "Altirra_815CrossDriveWrite", ATTestAltirra815CrossDriveWrite },
		{ "Altirra_815WriteBounds", ATTestAltirra815WriteBounds },
		{ "Altirra_815MediaInvalidation", ATTestAltirra815MediaInvalidation },
		{ "Altirra_815SIOReceive", ATTestAltirra815SIOReceive },
		{ "Altirra_815SIOTransmit", ATTestAltirra815SIOTransmit },
		{ "Altirra_815CommandReset", ATTestAltirra815CommandReset },
		{ "Altirra_815Audio", ATTestAltirra815Audio },
		{ "Altirra_815ResetShutdown", ATTestAltirra815ResetShutdown },
		{ "Altirra_815ReloadTrace", ATTestAltirra815ReloadTrace },
		{ "Altirra_ATR8000Interfaces", ATTestAltirraATR8000Interfaces },
		{ "Altirra_ATR8000Settings", ATTestAltirraATR8000Settings },
		{ "Altirra_ATR8000SparseSlots", ATTestAltirraATR8000SparseSlots },
		{ "Altirra_ATR8000Firmware", ATTestAltirraATR8000Firmware },
		{ "Altirra_ATR8000CPU", ATTestAltirraATR8000CPU },
		{ "Altirra_ATR8000Memory", ATTestAltirraATR8000Memory },
		{ "Altirra_ATR8000ROMBank", ATTestAltirraATR8000ROMBank },
		{ "Altirra_ATR8000DebugHistory", ATTestAltirraATR8000DebugHistory },
		{ "Altirra_ATR8000Selection", ATTestAltirraATR8000Selection },
		{ "Altirra_ATR8000MultiSelect", ATTestAltirraATR8000MultiSelect },
		{ "Altirra_ATR8000ReadSector", ATTestAltirraATR8000ReadSector },
		{ "Altirra_ATR8000WriteSector", ATTestAltirraATR8000WriteSector },
		{ "Altirra_ATR8000Side", ATTestAltirraATR8000Side },
		{ "Altirra_ATR8000Seek", ATTestAltirraATR8000Seek },
		{ "Altirra_ATR8000WriteProtect", ATTestAltirraATR8000WriteProtect },
		{ "Altirra_ATR8000MediaChange", ATTestAltirraATR8000MediaChange },
		{ "Altirra_ATR8000Clock", ATTestAltirraATR8000Clock },
		{ "Altirra_ATR8000CTCIRQ", ATTestAltirraATR8000CTCIRQ },
		{ "Altirra_ATR8000HALTNMI", ATTestAltirraATR8000HALTNMI },
		{ "Altirra_ATR8000SIOReceive", ATTestAltirraATR8000SIOReceive },
		{ "Altirra_ATR8000SIOTransmit", ATTestAltirraATR8000SIOTransmit },
		{ "Altirra_ATR8000CommandReset", ATTestAltirraATR8000CommandReset },
		{ "Altirra_ATR8000Audio", ATTestAltirraATR8000Audio },
		{ "Altirra_ATR8000SerialStatus", ATTestAltirraATR8000SerialStatus },
		{ "Altirra_ATR8000SerialTransmit", ATTestAltirraATR8000SerialTransmit },
		{ "Altirra_ATR8000SerialReceive", ATTestAltirraATR8000SerialReceive },
		{ "Altirra_ATR8000SerialDetach", ATTestAltirraATR8000SerialDetach },
		{ "Altirra_ATR8000Printer", ATTestAltirraATR8000Printer },
		{ "Altirra_ATR8000PrinterChild", ATTestAltirraATR8000PrinterChild },
		{ "Altirra_ATR8000ResetShutdown", ATTestAltirraATR8000ResetShutdown },
		{ "Emu_CTCTimer", ATTestEmuCTCTimer },
		{ "Emu_CTCExternalTrigger", ATTestEmuCTCExternalTrigger },
		{ "Emu_CTCCounter", ATTestEmuCTCCounter },
		{ "Emu_CTCZeroConstant", ATTestEmuCTCZeroConstant },
		{ "Emu_CTCCascade", ATTestEmuCTCCascade },
		{ "Emu_CTCPriority", ATTestEmuCTCPriority },
		{ "Emu_CTCResetPending", ATTestEmuCTCResetPending },
		{ "Emu_CTCEdges", ATTestEmuCTCEdges },
		{ "Altirra_PercomInterfaces", ATTestAltirraPercomInterfaces },
		{ "Altirra_PercomSettings", ATTestAltirraPercomSettings },
		{ "Altirra_PercomSparseSlots", ATTestAltirraPercomSparseSlots },
		{ "Altirra_PercomFirmware", ATTestAltirraPercomFirmware },
		{ "Altirra_PercomCPU", ATTestAltirraPercomCPU },
		{ "Altirra_PercomMemory", ATTestAltirraPercomMemory },
		{ "Altirra_PercomRegisters", ATTestAltirraPercomRegisters },
		{ "Altirra_PercomDebugHistory", ATTestAltirraPercomDebugHistory },
		{ "Altirra_PercomSelection", ATTestAltirraPercomSelection },
		{ "Altirra_PercomReadSector", ATTestAltirraPercomReadSector },
		{ "Altirra_PercomWriteSector", ATTestAltirraPercomWriteSector },
		{ "Altirra_PercomSide", ATTestAltirraPercomSide },
		{ "Altirra_PercomSeek", ATTestAltirraPercomSeek },
		{ "Altirra_PercomPositions", ATTestAltirraPercomPositions },
		{ "Altirra_PercomMediaChange", ATTestAltirraPercomMediaChange },
		{ "Altirra_PercomWriteProtect", ATTestAltirraPercomWriteProtect },
		{ "Altirra_PercomSerial", ATTestAltirraPercomSerial },
		{ "Altirra_PercomCTS", ATTestAltirraPercomCTS },
		{ "Altirra_PercomFIRQ", ATTestAltirraPercomFIRQ },
		{ "Altirra_PercomIRQ", ATTestAltirraPercomIRQ },
		{ "Altirra_PercomWatchdog", ATTestAltirraPercomWatchdog },
		{ "Altirra_PercomAudio", ATTestAltirraPercomAudio },
		{ "Altirra_PercomPrinter", ATTestAltirraPercomPrinter },
		{ "Altirra_PercomPrinterChild", ATTestAltirraPercomPrinterChild },
		{ "Altirra_PercomPrinterReset", ATTestAltirraPercomPrinterReset },
		{ "Altirra_PercomDualFDC", ATTestAltirraPercomDualFDC },
		{ "Altirra_PercomClock", ATTestAltirraPercomClock },
		{ "Altirra_PercomResetShutdown", ATTestAltirraPercomResetShutdown },
		{ "Altirra_AMDCInterfaces", ATTestAltirraAMDCInterfaces },
		{ "Altirra_AMDCSettings", ATTestAltirraAMDCSettings },
		{ "Altirra_AMDCSparseSlots", ATTestAltirraAMDCSparseSlots },
		{ "Altirra_AMDCFirmware", ATTestAltirraAMDCFirmware },
		{ "Altirra_AMDCCPU", ATTestAltirraAMDCCPU },
		{ "Altirra_AMDCMemory", ATTestAltirraAMDCMemory },
		{ "Altirra_AMDCSwitches", ATTestAltirraAMDCSwitches },
		{ "Altirra_AMDCDebugHistory", ATTestAltirraAMDCDebugHistory },
		{ "Altirra_AMDCSelection", ATTestAltirraAMDCSelection },
		{ "Altirra_AMDCReadSector", ATTestAltirraAMDCReadSector },
		{ "Altirra_AMDCWriteSector", ATTestAltirraAMDCWriteSector },
		{ "Altirra_AMDCSide", ATTestAltirraAMDCSide },
		{ "Altirra_AMDCSeek", ATTestAltirraAMDCSeek },
		{ "Altirra_AMDCPositions", ATTestAltirraAMDCPositions },
		{ "Altirra_AMDCMediaChange", ATTestAltirraAMDCMediaChange },
		{ "Altirra_AMDCWriteProtect", ATTestAltirraAMDCWriteProtect },
		{ "Altirra_AMDCACIA", ATTestAltirraAMDCACIA },
		{ "Altirra_AMDCEcho", ATTestAltirraAMDCEcho },
		{ "Altirra_AMDCRates", ATTestAltirraAMDCRates },
		{ "Altirra_AMDCCTS", ATTestAltirraAMDCCTS },
		{ "Altirra_AMDCFIRQ", ATTestAltirraAMDCFIRQ },
		{ "Altirra_AMDCWatchdog", ATTestAltirraAMDCWatchdog },
		{ "Altirra_AMDCAudio", ATTestAltirraAMDCAudio },
		{ "Altirra_AMDCResetShutdown", ATTestAltirraAMDCResetShutdown },
		{ "Emu_ACIA6850Reset", ATTestEmuACIA6850Reset },
		{ "Emu_ACIA6850Transmit", ATTestEmuACIA6850Transmit },
		{ "Emu_ACIA6850ResetPending", ATTestEmuACIA6850ResetPending },
		{ "Emu_ACIA6850Receive", ATTestEmuACIA6850Receive },
		{ "Emu_ACIA6850Rates", ATTestEmuACIA6850Rates },
		{ "Emu_ACIA6850IRQ", ATTestEmuACIA6850IRQ },
		{ "Altirra_IndusGTInterfaces", ATTestAltirraIndusGTInterfaces },
		{ "Altirra_IndusGTSettings", ATTestAltirraIndusGTSettings },
		{ "Altirra_IndusGTFirmware", ATTestAltirraIndusGTFirmware },
		{ "Altirra_IndusGTCPU", ATTestAltirraIndusGTCPU },
		{ "Altirra_IndusGTMemory", ATTestAltirraIndusGTMemory },
		{ "Altirra_IndusGTExtendedRAM", ATTestAltirraIndusGTExtendedRAM },
		{ "Altirra_IndusGTButtons", ATTestAltirraIndusGTButtons },
		{ "Altirra_IndusGTButtonMacros", ATTestAltirraIndusGTButtonMacros },
		{ "Altirra_IndusGTStatus", ATTestAltirraIndusGTStatus },
		{ "Altirra_IndusGTLED", ATTestAltirraIndusGTLED },
		{ "Altirra_IndusGTStepper", ATTestAltirraIndusGTStepper },
		{ "Altirra_IndusGTMotorAudio", ATTestAltirraIndusGTMotorAudio },
		{ "Altirra_IndusGTSpeaker", ATTestAltirraIndusGTSpeaker },
		{ "Altirra_IndusGTGeometry", ATTestAltirraIndusGTGeometry },
		{ "Altirra_IndusGTDebugHistory", ATTestAltirraIndusGTDebugHistory },
		{ "Altirra_IndusGTIRQ", ATTestAltirraIndusGTIRQ },
		{ "Altirra_IndusGTReadSector", ATTestAltirraIndusGTReadSector },
		{ "Altirra_IndusGTWriteSector", ATTestAltirraIndusGTWriteSector },
		{ "Altirra_IndusGTWriteProtect", ATTestAltirraIndusGTWriteProtect },
		{ "Altirra_IndusGTSerial", ATTestAltirraIndusGTSerial },
		{ "Altirra_IndusGTReceiveClock", ATTestAltirraIndusGTReceiveClock },
		{ "Altirra_IndusGTDiskChange", ATTestAltirraIndusGTDiskChange },
		{ "Altirra_IndusGTTiming", ATTestAltirraIndusGTTiming },
		{ "Altirra_IndusGTResetShutdown", ATTestAltirraIndusGTResetShutdown },
		{ "Altirra_SpeedyXFInterfaces", ATTestAltirraSpeedyXFInterfaces },
		{ "Altirra_SpeedyXFSettings", ATTestAltirraSpeedyXFSettings },
		{ "Altirra_SpeedyXFFirmware", ATTestAltirraSpeedyXFFirmware },
		{ "Altirra_SpeedyXFROMBanks", ATTestAltirraSpeedyXFROMBanks },
		{ "Altirra_SpeedyXFCPU", ATTestAltirraSpeedyXFCPU },
		{ "Altirra_SpeedyXFMemory", ATTestAltirraSpeedyXFMemory },
		{ "Altirra_SpeedyXFRegisters", ATTestAltirraSpeedyXFRegisters },
		{ "Altirra_SpeedyXFLED", ATTestAltirraSpeedyXFLED },
		{ "Altirra_SpeedyXFGeometry", ATTestAltirraSpeedyXFGeometry },
		{ "Altirra_SpeedyXFDebugTrace", ATTestAltirraSpeedyXFDebugTrace },
		{ "Altirra_SpeedyXFReadSector", ATTestAltirraSpeedyXFReadSector },
		{ "Altirra_SpeedyXFWriteSector", ATTestAltirraSpeedyXFWriteSector },
		{ "Altirra_SpeedyXFSide", ATTestAltirraSpeedyXFSide },
		{ "Altirra_SpeedyXFStepper", ATTestAltirraSpeedyXFStepper },
		{ "Altirra_SpeedyXFReady", ATTestAltirraSpeedyXFReady },
		{ "Altirra_SpeedyXFSerial", ATTestAltirraSpeedyXFSerial },
		{ "Altirra_SpeedyXFTiming", ATTestAltirraSpeedyXFTiming },
		{ "Altirra_SpeedyXFAudio", ATTestAltirraSpeedyXFAudio },
		{ "Altirra_SpeedyXFDiskChange", ATTestAltirraSpeedyXFDiskChange },
		{ "Altirra_SpeedyXFResetShutdown", ATTestAltirraSpeedyXFResetShutdown },
		{ "Altirra_FullDriveVariants", ATTestAltirraFullDriveVariants },
		{ "Altirra_FullDriveSettings", ATTestAltirraFullDriveSettings },
		{ "Altirra_FullDriveFirmware", ATTestAltirraFullDriveFirmware },
		{ "Altirra_FullDriveCompactFirmware", ATTestAltirraFullDriveCompactFirmware },
		{ "Altirra_FullDriveButtons", ATTestAltirraFullDriveButtons },
		{ "Altirra_FullDriveGeometry", ATTestAltirraFullDriveGeometry },
		{ "Altirra_FullDriveDebug", ATTestAltirraFullDriveDebug },
		{ "Altirra_FullDriveTrace", ATTestAltirraFullDriveTrace },
		{ "Altirra_FullDriveBaseMemory", ATTestAltirraFullDriveBaseMemory },
		{ "Altirra_FullDriveExpandedRAM", ATTestAltirraFullDriveExpandedRAM },
		{ "Altirra_FullDriveHappyBanks", ATTestAltirraFullDriveHappyBanks },
		{ "Altirra_FullDriveArchiverBanks", ATTestAltirraFullDriveArchiverBanks },
		{ "Altirra_FullDriveTurboBanks", ATTestAltirraFullDriveTurboBanks },
		{ "Altirra_FullDriveHappyMirrors", ATTestAltirraFullDriveHappyMirrors },
		{ "Altirra_FullDriveBitWriterRAM", ATTestAltirraFullDriveBitWriterRAM },
		{ "Altirra_FullDriveBitWriterTrack", ATTestAltirraFullDriveBitWriterTrack },
		{ "Altirra_FullDriveReadSector", ATTestAltirraFullDriveReadSector },
		{ "Altirra_FullDriveWriteSector", ATTestAltirraFullDriveWriteSector },
		{ "Altirra_FullDriveStepper", ATTestAltirraFullDriveStepper },
		{ "Altirra_FullDriveDensityMotor", ATTestAltirraFullDriveDensityMotor },
		{ "Altirra_FullDriveDiskChange", ATTestAltirraFullDriveDiskChange },
		{ "Altirra_FullDriveSerial", ATTestAltirraFullDriveSerial },
		{ "Altirra_FullDriveTiming", ATTestAltirraFullDriveTiming },
		{ "Altirra_FullDriveResetShutdown", ATTestAltirraFullDriveResetShutdown },
		{ "Altirra_XF551Interfaces", ATTestAltirraXF551Interfaces },
		{ "Altirra_XF551Settings", ATTestAltirraXF551Settings },
		{ "Altirra_XF551Firmware", ATTestAltirraXF551Firmware },
		{ "Altirra_XF551CPU", ATTestAltirraXF551CPU },
		{ "Altirra_XF551ROMBanks", ATTestAltirraXF551ROMBanks },
		{ "Altirra_XF551Registers", ATTestAltirraXF551Registers },
		{ "Altirra_XF551Geometry", ATTestAltirraXF551Geometry },
		{ "Altirra_XF551Debug", ATTestAltirraXF551Debug },
		{ "Altirra_XF551ReadSector", ATTestAltirraXF551ReadSector },
		{ "Altirra_XF551WriteSector", ATTestAltirraXF551WriteSector },
		{ "Altirra_XF551Side", ATTestAltirraXF551Side },
		{ "Altirra_XF551WriteProtect", ATTestAltirraXF551WriteProtect },
		{ "Altirra_XF551DiskChange", ATTestAltirraXF551DiskChange },
		{ "Altirra_XF551SerialReceive", ATTestAltirraXF551SerialReceive },
		{ "Altirra_XF551SerialTransmit", ATTestAltirraXF551SerialTransmit },
		{ "Altirra_XF551Command", ATTestAltirraXF551Command },
		{ "Altirra_XF551Audio", ATTestAltirraXF551Audio },
		{ "Altirra_XF551ResetShutdown", ATTestAltirraXF551ResetShutdown },
		{ "Altirra_FDCRegisters", ATTestAltirraFDCRegisters },
		{ "Altirra_FDCTypes", ATTestAltirraFDCTypes },
		{ "Altirra_FDCTiming", ATTestAltirraFDCTiming },
		{ "Altirra_FDCSensors", ATTestAltirraFDCSensors },
		{ "Altirra_FDCIndexMotor", ATTestAltirraFDCIndexMotor },
		{ "Altirra_FDCForceInterrupt", ATTestAltirraFDCForceInterrupt },
		{ "Altirra_FDCReset", ATTestAltirraFDCReset },
		{ "Altirra_FDCTrace", ATTestAltirraFDCTrace },
		{ "Altirra_FDCReadFM", ATTestAltirraFDCReadFM },
		{ "Altirra_FDCReadMFM", ATTestAltirraFDCReadMFM },
		{ "Altirra_FDCWriteFM", ATTestAltirraFDCWriteFM },
		{ "Altirra_FDCWriteMFM", ATTestAltirraFDCWriteMFM },
		{ "Altirra_FDCBootSectors", ATTestAltirraFDCBootSectors },
		{ "Altirra_FDCSideMapping", ATTestAltirraFDCSideMapping },
		{ "Altirra_FDCAddress", ATTestAltirraFDCAddress },
		{ "Altirra_FDCErrorSectors", ATTestAltirraFDCErrorSectors },
		{ "Altirra_FDCWeakSectors", ATTestAltirraFDCWeakSectors },
		{ "Altirra_FDCWriteProtect", ATTestAltirraFDCWriteProtect },
		{ "Altirra_FDCReadLostData", ATTestAltirraFDCReadLostData },
		{ "Altirra_FDCWriteLostData", ATTestAltirraFDCWriteLostData },
		{ "Altirra_FDCReadTrack", ATTestAltirraFDCReadTrack },
		{ "Altirra_FDCWriteTrack", ATTestAltirraFDCWriteTrack },
		{ "Altirra_FDCPersistence", ATTestAltirraFDCPersistence },
		{ "Altirra_FDCCPU", ATTestAltirraFDCCPU },
		{ "Altirra_DriveBaseBytes", ATTestAltirraDriveBaseBytes },
		{ "Altirra_DriveBaseByteWrap", ATTestAltirraDriveBaseByteWrap },
		{ "Altirra_DriveBaseBits", ATTestAltirraDriveBaseBits },
		{ "Altirra_DriveBaseBitFraming", ATTestAltirraDriveBaseBitFraming },
		{ "Altirra_DriveBaseBitReset", ATTestAltirraDriveBaseBitReset },
		{ "Altirra_DriveBaseCommands", ATTestAltirraDriveBaseCommands },
		{ "Altirra_DriveBaseCommandWrap", ATTestAltirraDriveBaseCommandWrap },
		{ "Altirra_DriveBaseCommandSupersede", ATTestAltirraDriveBaseCommandSupersede },
		{ "Altirra_DriveBaseChange", ATTestAltirraDriveBaseChange },
		{ "Altirra_DriveBaseChangeReset", ATTestAltirraDriveBaseChangeReset },
		{ "Altirra_DriveBaseFirmware", ATTestAltirraDriveBaseFirmware },
		{ "Altirra_DriveBaseAudio", ATTestAltirraDriveBaseAudio },
		{ "Altirra_DriveBaseWire", ATTestAltirraDriveBaseWire },
		{ "Altirra_DriveBaseTargetMemory", ATTestAltirraDriveBaseTargetMemory },
		{ "Altirra_DriveBaseTargetHistory", ATTestAltirraDriveBaseTargetHistory },
		{ "Altirra_DriveBaseTargetTiming", ATTestAltirraDriveBaseTargetTiming },
		{ "Altirra_DriveBaseTargetSteps", ATTestAltirraDriveBaseTargetSteps },
		{ "Altirra_DriveBaseTargetLifecycle", ATTestAltirraDriveBaseTargetLifecycle },
		{ "Altirra_PCLinkNames", ATTestAltirraPCLinkNames },
		{ "Altirra_PCLinkPaths", ATTestAltirraPCLinkPaths },
		{ "Altirra_PCLinkDirEntry", ATTestAltirraPCLinkDirEntry },
		{ "Altirra_PCLinkFile", ATTestAltirraPCLinkFile },
		{ "Altirra_PCLinkFileState", ATTestAltirraPCLinkFileState },
		{ "Altirra_PCLinkDirHandle", ATTestAltirraPCLinkDirHandle },
		{ "Altirra_PCLinkProtocol", ATTestAltirraPCLinkProtocol },
		{ "Altirra_PCLinkTransfer", ATTestAltirraPCLinkTransfer },
		{ "Altirra_PCLinkAppend", ATTestAltirraPCLinkAppend },
		{ "Altirra_PCLinkDirectory", ATTestAltirraPCLinkDirectory },
		{ "Altirra_PCLinkNavigation", ATTestAltirraPCLinkNavigation },
		{ "Altirra_PCLinkMutation", ATTestAltirraPCLinkMutation },
		{ "Altirra_PCLinkAttributes", ATTestAltirraPCLinkAttributes },
		{ "Altirra_PCLinkHandles", ATTestAltirraPCLinkHandles },
		{ "Altirra_PCLinkSettings", ATTestAltirraPCLinkSettings },
		{ "Altirra_PCLinkLifecycle", ATTestAltirraPCLinkLifecycle },
		{ "Altirra_PCLinkSerial", ATTestAltirraPCLinkSerial },
		{ "Altirra_PCLinkCPU", ATTestAltirraPCLinkCPU },
		{ "Altirra_HostParsing", ATTestAltirraHostParsing },
		{ "Altirra_HostWildcards", ATTestAltirraHostWildcards },
		{ "Altirra_HostSettings", ATTestAltirraHostSettings },
		{ "Altirra_HostBinary", ATTestAltirraHostBinary },
		{ "Altirra_HostPermissions", ATTestAltirraHostPermissions },
		{ "Altirra_HostText", ATTestAltirraHostText },
		{ "Altirra_HostDirectory", ATTestAltirraHostDirectory },
		{ "Altirra_HostNavigation", ATTestAltirraHostNavigation },
		{ "Altirra_HostMutation", ATTestAltirraHostMutation },
		{ "Altirra_HostLongNames", ATTestAltirraHostLongNames },
		{ "Altirra_HostAliases", ATTestAltirraHostAliases },
		{ "Altirra_HostPositions", ATTestAltirraHostPositions },
		{ "Altirra_HostOpenFailures", ATTestAltirraHostOpenFailures },
		{ "Altirra_HostNativeErrors", ATTestAltirraHostNativeErrors },
		{ "Altirra_HostLifecycle", ATTestAltirraHostLifecycle },
		{ "Altirra_HostCPU", ATTestAltirraHostCPU },
		{ "Altirra_IDERawImage", ATTestAltirraIDERawImage },
		{ "Altirra_IDEPhysicalDiskPaths", ATTestAltirraIDEPhysicalDiskPaths },
		{ "Altirra_BrowserCIOContract", ATTestAltirraBrowserCIOContract },
		{ "Altirra_BrowserFragmentedURL", ATTestAltirraBrowserFragmentedURL },
		{ "Altirra_BrowserSchemesAndCharacters", ATTestAltirraBrowserSchemesAndCharacters },
		{ "Altirra_BrowserLongURLRecovery", ATTestAltirraBrowserLongURLRecovery },
		{ "Altirra_BrowserOpenCloseDiscard", ATTestAltirraBrowserOpenCloseDiscard },
		{ "Altirra_BrowserDenyCooldown", ATTestAltirraBrowserDenyCooldown },
		{ "Altirra_BrowserCooldownClockWrap", ATTestAltirraBrowserCooldownClockWrap },
		{ "Altirra_BrowserMultipleLines", ATTestAltirraBrowserMultipleLines },
		{ "Altirra_IDEPhysicalDiskReadOnly", ATTestAltirraIDEPhysicalDiskReadOnly },
		{ "Altirra_IDEPhysicalDiskBounds", ATTestAltirraIDEPhysicalDiskBounds },
		{ "Altirra_IDEPhysicalDiskShortRead", ATTestAltirraIDEPhysicalDiskShortRead },
		{ "Altirra_IDEPhysicalDiskLargeOffset", ATTestAltirraIDEPhysicalDiskLargeOffset },
		{ "Altirra_IDEPhysicalDiskLifecycle", ATTestAltirraIDEPhysicalDiskLifecycle },
		{ "Altirra_IDEHardDiskFactoryRaw", ATTestAltirraIDEHardDiskFactoryRaw },
		{ "Altirra_IDEHardDiskFactoryVHD", ATTestAltirraIDEHardDiskFactoryVHD },
		{ "Altirra_IDEHardDiskFactoryPhysical", ATTestAltirraIDEHardDiskFactoryPhysical },
		{ "Altirra_IDEVHDImage", ATTestAltirraIDEVHDImage },
		{ "Altirra_KernelDB", ATTestAltirraKernelDB },
		{ "Altirra_OSTracing", ATTestAltirraOSTracing },
		{ "Altirra_OSHelper", ATTestAltirraOSHelper },
		{ "Altirra_PNG", ATTestAltirraPNG },
		{ "Altirra_PNGEncoder", ATTestAltirraPNGEncoder },
		{ "Altirra_PBI", ATTestAltirraPBI },
		{ "Altirra_PCLinkError", ATTestAltirraPCLinkError },
		{ "Altirra_PaletteGenerator", ATTestAltirraPaletteGenerator },
		{ "Altirra_PaletteSolver", ATTestAltirraPaletteSolver },
		{ "Altirra_SaveStateTypes", ATTestAltirraSaveStateTypes },
		{ "Altirra_SaveStateReader", ATTestAltirraSaveStateReader },
		{ "Altirra_SaveStateIO", ATTestAltirraSaveStateIO },
		{ "Altirra_Printer1020Font", ATTestAltirraPrinter1020Font },
		{ "Altirra_Printer1020", ATTestAltirraPrinter1020 },
		{ "Altirra_PrinterBase", ATTestAltirraPrinterBase },
		{ "Altirra_PrinterFonts", ATTestAltirraPrinterFonts },
		{ "Altirra_PrinterOutput", ATTestAltirraPrinterOutput },
		{ "Altirra_Printers", ATTestAltirraPrinters },
		{ "Altirra_PrinterTTFEncoder", ATTestAltirraPrinterTTFEncoder },
		{ "Altirra_SAPConverter", ATTestAltirraSAPConverter },
		{ "Altirra_PokeyTrace", ATTestAltirraPokeyTrace },
		{ "Altirra_PokeySaveCompat", ATTestAltirraPokeySaveCompat },
		{ "Altirra_Trace", ATTestAltirraTrace },
		{ "Altirra_TraceCPU", ATTestAltirraTraceCPU },
		{ "Altirra_TraceVideo", ATTestAltirraTraceVideo },
		{ "Altirra_TraceFileEncoding", ATTestAltirraTraceFileEncoding },
		{ "Altirra_TraceFileFormat", ATTestAltirraTraceFileFormat },
		{ "Altirra_TraceTape", ATTestAltirraTraceTape },
		{ "Altirra_TraceImportAtari800WinPlus", ATTestAltirraTraceImportAtari800WinPlus },
		{ "Altirra_TraceImportAtari800Five", ATTestAltirraTraceImportAtari800Five },
		{ "Altirra_TraceImportAtari800SkipsInvalidLines", ATTestAltirraTraceImportAtari800SkipsInvalidLines },
		{ "Altirra_CompatEDBTable", ATTestAltirraCompatEDBTable },
		{ "Altirra_CompatMarkerEquality", ATTestAltirraCompatMarkerEquality },
		{ "Altirra_CompatEDBSaveLoad", ATTestAltirraCompatEDBSaveLoad },
		{ "Altirra_CompatEDBCompiledLookup", ATTestAltirraCompatEDBCompiledLookup },
		{ "Altirra_UpdateFeed", ATTestAltirraUpdateFeed },
		{ "Altirra_UIAccessors", ATTestAltirraUIAccessors },
		{ "Altirra_UIFileFilters", ATTestAltirraUIFileFilters },
		{ "Altirra_SimEventManager", ATTestAltirraSimEventManager },
		{ "Altirra_StartupLogger", ATTestAltirraStartupLogger },
		{ "Altirra_TextDOM", ATTestAltirraTextDOM },
		{ "Altirra_VideoStillImage", ATTestAltirraVideoStillImage },
		{ "Altirra_VideoManager", ATTestAltirraVideoManager },
		{ "Altirra_VersionInfo", ATTestAltirraVersionInfo },
		{ "Altirra_VBXEState", ATTestAltirraVBXEState },
		{ "Altirra_VBXEMemory", ATTestAltirraVBXEMemory },
		{ "Altirra_VBXEBlitter", ATTestAltirraVBXEBlitter },
		{ "Altirra_VBXEVideo", ATTestAltirraVBXEVideo },
		{ "Altirra_VBXEDevice", ATTestAltirraVBXEDevice },
		{ "Altirra_GTIARegisters", ATTestAltirraGTIARegisters },
		{ "Altirra_GTIASnapshot", ATTestAltirraGTIASnapshot },
		{ "Altirra_GTIAPlayfield", ATTestAltirraGTIAPlayfield },
		{ "Altirra_ANTICRegisters", ATTestAltirraANTICRegisters },
		{ "Altirra_ANTICTiming", ATTestAltirraANTICTiming },
		{ "Altirra_ANTICSnapshot", ATTestAltirraANTICSnapshot },
		{ "Altirra_ANTICKernels", ATTestAltirraANTICKernels },
		{ "Altirra_PIAInputs", ATTestAltirraPIAInputs },
		{ "Altirra_ProfileBuilder", ATTestAltirraProfileBuilder },
		{ "Altirra_CPUHeatMapMemory", ATTestAltirraCPUHeatMapMemory },
		{ "Altirra_CPUHeatMapPropagation", ATTestAltirraCPUHeatMapPropagation },
		{ "Altirra_CPUHeatMapStack", ATTestAltirraCPUHeatMapStack },
		{ "Altirra_CPUHeatMapTraps", ATTestAltirraCPUHeatMapTraps },
		{ "Altirra_CPUHeatMapDiagnostics", ATTestAltirraCPUHeatMapDiagnostics },
		{ "Altirra_ProfileCounters", ATTestAltirraProfileCounters },
		{ "Altirra_ProfileFrames", ATTestAltirraProfileFrames },
		{ "Altirra_ProfileCallGraph", ATTestAltirraProfileCallGraph },
		{ "Altirra_PIARegisters", ATTestAltirraPIARegisters },
		{ "Altirra_PIAIRQ", ATTestAltirraPIAIRQ },
		{ "Altirra_PIAFloating", ATTestAltirraPIAFloating },
		{ "Altirra_PIASnapshot", ATTestAltirraPIASnapshot },
		{ "Altirra_PIACountedInputs", ATTestAltirraPIACountedInputs },
		{ "Audio_PokeyRegisters", ATTestAudioPokeyRegisters },
		{ "Audio_PokeyTimers", ATTestAudioPokeyTimers },
		{ "Audio_Filters", ATTestAudioFilters },
		{ "Audio_EdgePlayer", ATTestAudioEdgePlayer },
		{ "Audio_NativeOutput", ATTestAudioNativeOutput },
		{ "Audio_NativeBackend", ATTestAudioNativeBackend },
		{ "Audio_Output", ATTestAudioOutput },
		{ "Audio_RingBuffer", ATTestAudioRingBuffer },
		{ "Core_Checksum", ATTestCoreChecksum },
		{ "Core_FFT", ATTestCoreFFT },
		{ "Core_TimerService", ATTestCoreTimerService },
		{ "IO_CartridgeImage", ATTestIOCartridgeImage },
		{ "IO_CassetteAudioFilters", ATTestIOCassetteAudioFilters },
		{ "IO_CassetteDecoder", ATTestIOCassetteDecoder },
		{ "IO_FLACAccel", ATTestIOFLACAccel },
		{ "IO_Vorbis", ATTestIOVorbis },
		{ "Kasumi_Resolve4x", ATTestKasumiResolve4x },
		{ "Kasumi_ResampleStages", ATTestKasumiResampleStages },
		{ "Kasumi_YCbCr709", ATTestKasumiYCbCr709 },
		{ "Kasumi_YUVReference", ATTestKasumiYUVReference },
		{ "Net_NativeAddress", ATTestNetNativeAddress },
		{ "Net_LookupWorker", ATTestNetLookupWorker },
		{ "Net_NativeSockets", ATTestNetNativeSockets },
		{ "Net_NativeSocketsQueuedAccept", ATTestNetNativeSocketsQueuedAccept },
		{ "Net_SocketWorker", ATTestNetSocketWorker },
		{ "Net_VxlanTunnel", ATTestNetVxlanTunnel },
		{ "Tessa_Config", ATTestTessaConfig },
		{ "Tessa_Context", ATTestTessaContext },
		{ "Tessa_Format", ATTestTessaFormat },
		{ "Tessa_Program", ATTestTessaProgram },
		{ "VDDisplay_Bicubic", ATTestVDDisplayBicubic },
		{ "VDDisplay_Bloom", ATTestVDDisplayBloom },
		{ "VDDisplay_CustomEffect", ATTestVDDisplayCustomEffect },
		{ "VDDisplay_DisplayTypes", ATTestVDDisplayDisplayTypes },
		{ "VDDisplay_FontBitmap", ATTestVDDisplayFontBitmap },
		{ "VDDisplay_FrameQueue", ATTestVDDisplayFrameQueue },
		{ "VDDisplay_PresentationBuffer", ATTestVDDisplayPresentationBuffer },
		{ "VDDisplay_Logging", ATTestVDDisplayLogging },
		{ "VDDisplay_RenderCache", ATTestVDDisplayRenderCache },
		{ "VDDisplay_Renderer", ATTestVDDisplayRenderer },
		{ "VDDisplay_RendererSoft", ATTestVDDisplayRendererSoft },
		{ "VDDisplay_ScreenFX", ATTestVDDisplayScreenFX },
		{ "VDDisplay_SoftwareComposition", ATTestVDDisplaySoftwareComposition },
		{ "VDDisplay_TextRenderer", ATTestVDDisplayTextRenderer },
#if defined(__APPLE__)
		{ "VDDisplay_ViewMac", ATTestVDDisplayViewMac },
		{ "VDDisplay_AdapterMac", ATTestVDDisplayAdapterMac },
		{ "VDDisplay_CompositionMac", ATTestVDDisplayCompositionMac },
		{ "VDDisplay_NativeViewMac", ATTestVDDisplayNativeViewMac },
		{ "Altirra_Video1090Mac", ATTestAltirraVideo1090Mac },
		{ "Altirra_VideoBit3Mac", ATTestAltirraVideoBit3Mac },
		{ "Altirra_MidiOutputMacRender", ATTestAltirraMidiOutputMacRender },
		{ "Altirra_BrowserMacPresentation", ATTestAltirraBrowserMacPresentation },
		{ "Altirra_UICommandsMacMachineState", ATTestAltirraUICommandsMacMachineState },
		{ "Altirra_UICommandFilesMacOpenAndBoot", ATTestAltirraUICommandFilesMacOpenAndBoot },
		{ "Altirra_UICommandFilesMacStateRoundTrip", ATTestAltirraUICommandFilesMacStateRoundTrip },
		{ "Altirra_UICommandFilesMacRejectNonState", ATTestAltirraUICommandFilesMacRejectNonState },
		{ "Altirra_CustomDeviceMacAttach", ATTestAltirraCustomDeviceMacAttach },
		{ "Altirra_PipeSerialMacLifecycleAndSettings", ATTestAltirraPipeSerialMacLifecycleAndSettings },
		{ "Altirra_GenericConfigMacCommit", ATTestAltirraGenericConfigMacCommit },
		{ "Altirra_GenericConfigMacCancelIsTransactional", ATTestAltirraGenericConfigMacCancelIsTransactional },
		{ "Altirra_GenericConfigMacDefaultRemoval", ATTestAltirraGenericConfigMacDefaultRemoval },
		{ "Altirra_GenericConfigMacValidationStaysOpen", ATTestAltirraGenericConfigMacValidationStaysOpen },
		{ "Altirra_GenericConfigMacControllerInitialValues", ATTestAltirraGenericConfigMacControllerInitialValues },
		{ "Altirra_NetSerialConfigMacValidationAndCommit", ATTestAltirraNetSerialConfigMacValidationAndCommit },
		{ "Altirra_NetSerialConfigMacCancelTransactional", ATTestAltirraNetSerialConfigMacCancelTransactional },
		{ "Altirra_AdapterConfigMac850SoundBoard", ATTestAltirraAdapterConfigMac850SoundBoard },
		{ "Altirra_NetSerialConfigMacSIOBridgeLoopback", ATTestAltirraNetSerialConfigMacSIOBridgeLoopback },
		{ "Altirra_ComputerEyesMacSliderCommitAndCancel", ATTestAltirraComputerEyesMacSliderCommitAndCancel },
		{ "Altirra_ParFileWriterMacRequiredPathAndOutput", ATTestAltirraParFileWriterMacRequiredPathAndOutput },
		{ "Altirra_CorvusMacOptionsAndSettings", ATTestAltirraCorvusMacOptionsAndSettings },
		{ "Altirra_XEP80MacPortMappingAndSettings", ATTestAltirraXEP80MacPortMappingAndSettings },
		{ "Altirra_815MacDriveAndInvertOptions", ATTestAltirra815MacDriveAndInvertOptions },
		{ "Altirra_SIDE3MacDefaultsAndOptions", ATTestAltirraSIDE3MacDefaultsAndOptions },
		{ "Altirra_VBXEMacOptionsAndSettings", ATTestAltirraVBXEMacOptionsAndSettings },
		{ "Altirra_KMKJZIDEMacOptionsAndSettings", ATTestAltirraKMKJZIDEMacOptionsAndSettings },
		{ "Altirra_CovoxMacRangesChannelsAndFallback", ATTestAltirraCovoxMacRangesChannelsAndFallback },
		{ "Altirra_KMKJZIDE2MacOptionsAndSettings", ATTestAltirraKMKJZIDE2MacOptionsAndSettings },
		{ "Altirra_ATR8000MacDrivesAndSignals", ATTestAltirraATR8000MacDrivesAndSignals },
		{ "Altirra_PercomRFDMacOptionsAndSettings", ATTestAltirraPercomRFDMacOptionsAndSettings },
		{ "Altirra_PercomATMacOptionsAndSettings", ATTestAltirraPercomATMacOptionsAndSettings },
		{ "Altirra_PercomATSPDMacOptionsAndSettings", ATTestAltirraPercomATSPDMacOptionsAndSettings },
		{ "Altirra_AMDCMacSwitchesAndSettings", ATTestAltirraAMDCMacSwitchesAndSettings },
		{ "Altirra_VirtFATMacRequiredPathAndDevices", ATTestAltirraVirtFATMacRequiredPathAndDevices },
		{ "Altirra_GenericDirectoryPickerMac", ATTestAltirraGenericDirectoryPickerMac },
		{ "Altirra_Happy810MacRateAndSettings", ATTestAltirraHappy810MacRateAndSettings },
		{ "Altirra_Happy810MacInactiveRateAndCancel", ATTestAltirraHappy810MacInactiveRateAndCancel },
		{ "Altirra_DongleMacMappingAndSettings", ATTestAltirraDongleMacMappingAndSettings },
		{ "Altirra_DongleMacValidationAndCancel", ATTestAltirraDongleMacValidationAndCancel },
		{ "Altirra_VeronicaMacVersionAndSettings", ATTestAltirraVeronicaMacVersionAndSettings },
		{ "Altirra_BlackBoxMacOptionsAndSettings", ATTestAltirraBlackBoxMacOptionsAndSettings },
		{ "Altirra_StringDropDownMacTermsAndCustomValues", ATTestAltirraStringDropDownMacTermsAndCustomValues },
		{ "Altirra_StringDropDownMacEditableAndTransactional", ATTestAltirraStringDropDownMacEditableAndTransactional },
		{ "Altirra_ModemMacCommonSettingsAndDependencies", ATTestAltirraModemMacCommonSettingsAndDependencies },
		{ "Altirra_ModemMacListenerValidationAndCancel", ATTestAltirraModemMacListenerValidationAndCancel },
		{ "Altirra_ModemMacModelControlsAndSettings", ATTestAltirraModemMacModelControlsAndSettings },
		{ "Altirra_SX212MacRatesAndCancellation", ATTestAltirraSX212MacRatesAndCancellation },
		{ "Altirra_MyIDE2MacVersionAndSettings", ATTestAltirraMyIDE2MacVersionAndSettings },
		{ "Altirra_DiskDriveFullMacIdsAndDevices", ATTestAltirraDiskDriveFullMacIdsAndDevices },
		{ "Altirra_QuickStateMacEmptyLoadAndArguments", ATTestAltirraQuickStateMacEmptyLoadAndArguments },
		{ "Altirra_QuickStateMacRAMCPUAndExecution", ATTestAltirraQuickStateMacRAMCPUAndExecution },
		{ "Altirra_QuickStateMacReplaceAndRepeatLoad", ATTestAltirraQuickStateMacReplaceAndRepeatLoad },
		{ "Altirra_QuickStateMacLifecycleAndAppIsolation", ATTestAltirraQuickStateMacLifecycleAndAppIsolation },
		{ "Altirra_QuickStateMacPartialSaveCancellation", ATTestAltirraQuickStateMacPartialSaveCancellation },
		{ "Altirra_MouseInputMacPresetsAndLifecycle", ATTestAltirraMouseInputMacPresetsAndLifecycle },
		{ "Altirra_MouseInputMacWindowBeamAndMapChange", ATTestAltirraMouseInputMacWindowBeamAndMapChange },
		{ "NativeUI_MouseCaptureMac", ATTestNativeUIMouseCaptureMac },
		{ "Altirra_JoystickMacXboxConsoleControls", ATTestAltirraJoystickMacXboxConsoleControls },
		{ "Altirra_JoystickMacMultiplePorts", ATTestAltirraJoystickMacMultiplePorts },
		{ "Altirra_JoystickSetupPreviewCancel", ATTestAltirraJoystickSetupPreviewCancel },
		{ "Altirra_JoystickSetupAcceptDefaultsAndRange", ATTestAltirraJoystickSetupAcceptDefaultsAndRange },
		{ "Altirra_JoystickSetupChooserAndLifecycle", ATTestAltirraJoystickSetupChooserAndLifecycle },
		{ "Altirra_JoystickMacPresetsAndButtonRoute", ATTestAltirraJoystickMacPresetsAndButtonRoute },
		{ "Altirra_JoystickMacPausedPollAndRescan", ATTestAltirraJoystickMacPausedPollAndRescan },
		{ "Altirra_JoystickMacApplicationIsolation", ATTestAltirraJoystickMacApplicationIsolation },
		{ "Altirra_JoystickMacNativeSourceLifecycle", ATTestAltirraJoystickMacNativeSourceLifecycle },
		{ "Altirra_JoystickMacAxisMapping", ATTestAltirraJoystickMacAxisMapping },
		{ "Altirra_JoystickMacHatSwitch", ATTestAltirraJoystickMacHatSwitch },
		{ "Altirra_JoystickMacStableIdentityAndPairing", ATTestAltirraJoystickMacStableIdentityAndPairing },
		{ "Altirra_DevicesMacWindowAndBusMutation", ATTestAltirraDevicesMacWindowAndBusMutation },
		{ "Altirra_DevicesMacConfigurationFiles", ATTestAltirraDevicesMacConfigurationFiles },
		{ "Altirra_DevicesMacDetachCancelsRefresh", ATTestAltirraDevicesMacDetachCancelsRefresh },
		{ "Altirra_DevicesApplicationMacCatalogAndLifecycle", ATTestAltirraDevicesApplicationMacCatalogAndLifecycle },
		{ "Altirra_PipeSerialMacOccupiedEndpointRollback", ATTestAltirraPipeSerialMacOccupiedEndpointRollback },
		{ "Altirra_CustomDeviceMacUICommand", ATTestAltirraCustomDeviceMacUICommand },
		{ "Altirra_CustomDeviceMacCancelAfterClose", ATTestAltirraCustomDeviceMacCancelAfterClose },
		{ "Altirra_UICommandsMacPauseResetAndArguments", ATTestAltirraUICommandsMacPauseResetAndArguments },
		{ "Altirra_BrowserMacDeny", ATTestAltirraBrowserMacDeny },
		{ "Altirra_BrowserMacApplicationToggle", ATTestAltirraBrowserMacApplicationToggle },
		{ "Altirra_BrowserMacApplicationRequest", ATTestAltirraBrowserMacApplicationRequest },
		{ "Altirra_MidiOutputMacReset", ATTestAltirraMidiOutputMacReset },
		{ "Altirra_GTIADisplayMac", ATTestAltirraGTIADisplayMac },
		{ "Altirra_GTIAFrameMac", ATTestAltirraGTIAFrameMac },
		{ "Altirra_ANTICFrameMac", ATTestAltirraANTICFrameMac },
		{ "Altirra_ConsoleMac", ATTestAltirraConsoleMac },
		{ "Altirra_UIRenderMacControls", ATTestAltirraUIRenderMacControls },
		{ "Altirra_UIRenderMacLayout", ATTestAltirraUIRenderMacLayout },
		{ "Altirra_UIRenderMacCloseDuringUpdate", ATTestAltirraUIRenderMacCloseDuringUpdate },
		{ "Altirra_EnhancedTextMacHardwarePresentation", ATTestAltirraEnhancedTextMacHardwarePresentation },
		{ "Altirra_EnhancedTextMacSoftwareCIO", ATTestAltirraEnhancedTextMacSoftwareCIO },
		{ "Altirra_EnhancedTextMacModeTransitions", ATTestAltirraEnhancedTextMacModeTransitions },
		{ "Altirra_EnhancedTextMacSoftwareRoutingAndPaste", ATTestAltirraEnhancedTextMacSoftwareRoutingAndPaste },
		{ "Altirra_EnhancedTextMacNativeInputEvents", ATTestAltirraEnhancedTextMacNativeInputEvents },
		{ "Altirra_EnhancedTextMacResizeAndLifecycle", ATTestAltirraEnhancedTextMacResizeAndLifecycle },
		{ "Altirra_SpeedMacRateBudgetAndAudio", ATTestAltirraSpeedMacRateBudgetAndAudio },
		{ "Altirra_SpeedMacFrameModesAndVideoStandards", ATTestAltirraSpeedMacFrameModesAndVideoStandards },
		{ "Altirra_SpeedMacWarpSourcesAndSlowMotion", ATTestAltirraSpeedMacWarpSourcesAndSlowMotion },
		{ "Altirra_SpeedMacPersistenceAndRecreateDefaults", ATTestAltirraSpeedMacPersistenceAndRecreateDefaults },
		{ "Altirra_SpeedMacValidationAndNoReset", ATTestAltirraSpeedMacValidationAndNoReset },
		{ "Altirra_SpeedMacInvalidPreferencesUseDefaults", ATTestAltirraSpeedMacInvalidPreferencesUseDefaults },
		{ "Altirra_CaptionMacDefaultAndLiveMachineState", ATTestAltirraCaptionMacDefaultAndLiveMachineState },
		{ "Altirra_CaptionMacCustomUnicodeAndDebuggerState", ATTestAltirraCaptionMacCustomUnicodeAndDebuggerState },
		{ "Altirra_CaptionMacFPSAndLiveFrameCounter", ATTestAltirraCaptionMacFPSAndLiveFrameCounter },
		{ "Altirra_CaptionMacInvalidTemplateRollsBack", ATTestAltirraCaptionMacInvalidTemplateRollsBack },
		{ "Altirra_CaptionMacPreferencePersistenceAndFallback", ATTestAltirraCaptionMacPreferencePersistenceAndFallback },
		{ "Altirra_CaptionMacDestroyDuringTitleChange", ATTestAltirraCaptionMacDestroyDuringTitleChange },
		{ "Altirra_CaptionSettingsMacTemplateValidation", ATTestAltirraCaptionSettingsMacTemplateValidation },
		{ "Altirra_CaptionSettingsMacDialogValidationAndUnicode", ATTestAltirraCaptionSettingsMacDialogValidationAndUnicode },
		{ "Altirra_CaptionSettingsMacDialogRestoreAndCancel", ATTestAltirraCaptionSettingsMacDialogRestoreAndCancel },
		{ "Altirra_ApplicationActivityMacInactiveFreezeAndResume", ATTestAltirraApplicationActivityMacInactiveFreezeAndResume },
		{ "Altirra_ApplicationActivityMacDisabledContinuesAndChildWindow", ATTestAltirraApplicationActivityMacDisabledContinuesAndChildWindow },
		{ "Altirra_ApplicationActivityMacManualPauseAndDebuggerStop", ATTestAltirraApplicationActivityMacManualPauseAndDebuggerStop },
		{ "Altirra_ApplicationActivityMacToggleWhileInactive", ATTestAltirraApplicationActivityMacToggleWhileInactive },
		{ "Altirra_ApplicationActivityMacPersistenceAndEmbeddingOptOut", ATTestAltirraApplicationActivityMacPersistenceAndEmbeddingOptOut },
		{ "Altirra_ApplicationActivityMacDestroyDetachesNotifications", ATTestAltirraApplicationActivityMacDestroyDetachesNotifications },
		{ "Altirra_PowerOnDelayMacCommandsAndNoReset", ATTestAltirraPowerOnDelayMacCommandsAndNoReset },
		{ "Altirra_PowerOnDelayMacAppliesOnNextColdReset", ATTestAltirraPowerOnDelayMacAppliesOnNextColdReset },
		{ "Altirra_PowerOnDelayMacPALAndNTSCThresholds", ATTestAltirraPowerOnDelayMacPALAndNTSCThresholds },
		{ "Altirra_PowerOnDelayMacPreferenceStartupAndRecreate", ATTestAltirraPowerOnDelayMacPreferenceStartupAndRecreate },
		{ "Altirra_PowerOnDelayMacEmbeddingIgnoresPreferences", ATTestAltirraPowerOnDelayMacEmbeddingIgnoresPreferences },
		{ "Altirra_PowerOnDelayMacMalformedPreferencesFallback", ATTestAltirraPowerOnDelayMacMalformedPreferencesFallback },
		{ "Altirra_ApplicationMenuMacCanonicalHierarchyAndOrder", ATTestAltirraApplicationMenuMacCanonicalHierarchyAndOrder },
		{ "Altirra_ApplicationMenuMacCommandIdentityAndDisabledFallback", ATTestAltirraApplicationMenuMacCommandIdentityAndDisabledFallback },
		{ "Altirra_ApplicationMenuMacResolvedActionDispatch", ATTestAltirraApplicationMenuMacResolvedActionDispatch },
		{ "Altirra_ApplicationMenuMacDynamicAnchorsAndMnemonics", ATTestAltirraApplicationMenuMacDynamicAnchorsAndMnemonics },
		{ "Altirra_ApplicationMenuMacAutoreleaseAndRebuildOwnership", ATTestAltirraApplicationMenuMacAutoreleaseAndRebuildOwnership },
		{ "Altirra_ApplicationMenuMacRejectsInvalidDepth", ATTestAltirraApplicationMenuMacRejectsInvalidDepth },
		{ "Altirra_SystemSettingsMacWindowLifecycle", ATTestAltirraSystemSettingsMacWindowLifecycle },
		{ "Altirra_SystemSettingsMacLeafDispatchAndSubmenuOwnership", ATTestAltirraSystemSettingsMacLeafDispatchAndSubmenuOwnership },
		{ "Altirra_SystemSettingsMacRebuildShowsLateMenuItems", ATTestAltirraSystemSettingsMacRebuildShowsLateMenuItems },
		{ "Altirra_SystemSettingsMacParentCloseDetaches", ATTestAltirraSystemSettingsMacParentCloseDetaches },
		{ "Altirra_SystemSettingsMacReentrantDetachDuringDispatch", ATTestAltirraSystemSettingsMacReentrantDetachDuringDispatch },
		{ "Altirra_BootStorageMacMaskAndSelectedTargets", ATTestAltirraBootStorageMacMaskAndSelectedTargets },
		{ "Altirra_BootStorageMacOpenImagePreservesUnselected", ATTestAltirraBootStorageMacOpenImagePreservesUnselected },
		{ "Altirra_BootStorageMacCommandsAndArguments", ATTestAltirraBootStorageMacCommandsAndArguments },
		{ "Altirra_BootStorageMacInvalidAndIncompatiblePreserveState", ATTestAltirraBootStorageMacInvalidAndIncompatiblePreserveState },
		{ "Altirra_BootStorageMacDirtyHeadlessCancelAndAlertChoices", ATTestAltirraBootStorageMacDirtyHeadlessCancelAndAlertChoices },
		{ "Altirra_BootStorageMacOpenReplacementDirtySlot", ATTestAltirraBootStorageMacOpenReplacementDirtySlot },
		{ "Altirra_BootStorageMacSnapshotAndProgramUnload", ATTestAltirraBootStorageMacSnapshotAndProgramUnload },
		{ "Altirra_BootStorageMacPreferencesAndEmbedding", ATTestAltirraBootStorageMacPreferencesAndEmbedding },
		{ "Altirra_BootStorageMacReentrantBusyAndDestroy", ATTestAltirraBootStorageMacReentrantBusyAndDestroy },
		{ "Altirra_ResetPolicyMacDefaultFlagsAndCommands", ATTestAltirraResetPolicyMacDefaultFlagsAndCommands },
		{ "Altirra_ResetPolicyMacBasicAndVideoOff", ATTestAltirraResetPolicyMacBasicAndVideoOff },
		{ "Altirra_ResetPolicyMacBasicZeroTickAndAdvancedPrompt", ATTestAltirraResetPolicyMacBasicZeroTickAndAdvancedPrompt },
		{ "Altirra_ResetPolicyMacVideoZeroTickAndAdvancedPrompt", ATTestAltirraResetPolicyMacVideoZeroTickAndAdvancedPrompt },
		{ "Altirra_ResetPolicyMacVideo5200AndSameValue", ATTestAltirraResetPolicyMacVideo5200AndSameValue },
		{ "Altirra_ResetPolicyMacCartridgeAttachDetachAndSecondary", ATTestAltirraResetPolicyMacCartridgeAttachDetachAndSecondary },
		{ "Altirra_ResetPolicyMacAdvancedCartridgePromptAndPausedState", ATTestAltirraResetPolicyMacAdvancedCartridgePromptAndPausedState },
		{ "Altirra_ResetPolicyMacCartridgeOffAndForcedMode", ATTestAltirraResetPolicyMacCartridgeOffAndForcedMode },
		{ "Altirra_ResetPolicyMacDirtyCartridgeCancelAndAccept", ATTestAltirraResetPolicyMacDirtyCartridgeCancelAndAccept },
		{ "Altirra_ResetPolicyMacGenericOpenAndForceAPI", ATTestAltirraResetPolicyMacGenericOpenAndForceAPI },
		{ "Altirra_ResetPolicyMacPreferencesAndDestroyDuringAlert", ATTestAltirraResetPolicyMacPreferencesAndDestroyDuringAlert },
		{ "Altirra_BootSettingsMacDialogControlsAndSeeds", ATTestAltirraBootSettingsMacDialogControlsAndSeeds },
		{ "Altirra_BootSettingsMacDisabledAndDestroyedDialog", ATTestAltirraBootSettingsMacDisabledAndDestroyedDialog },
		{ "Altirra_BootOptionsMacCommandsAndSeed", ATTestAltirraBootOptionsMacCommandsAndSeed },
		{ "Altirra_BootOptionsMacPreferenceValidationAndRecreate", ATTestAltirraBootOptionsMacPreferenceValidationAndRecreate },
		{ "Altirra_DisplayOptionsMacCommandsAndNoMachineMutation", ATTestAltirraDisplayOptionsMacCommandsAndNoMachineMutation },
		{ "Altirra_DisplayOptionsMacValidationPersistenceAndEmbedding", ATTestAltirraDisplayOptionsMacValidationPersistenceAndEmbedding },
		{ "Altirra_DisplayOptionsMacDestinationMapping", ATTestAltirraDisplayOptionsMacDestinationMapping },
		{ "Altirra_PanZoomMacToolActivationEscapeAndNoReset", ATTestAltirraPanZoomMacToolActivationEscapeAndNoReset },
		{ "Altirra_PanZoomMacGesturesAndBackgroundFallback", ATTestAltirraPanZoomMacGesturesAndBackgroundFallback },
		{ "Altirra_PanZoomMacCancellationAndRecreate", ATTestAltirraPanZoomMacCancellationAndRecreate },
		{ "Altirra_LightPenCalibrationMacCommandRestartEscapeAndExclusivity", ATTestAltirraLightPenCalibrationMacCommandRestartEscapeAndExclusivity },
		{ "Altirra_LightPenCalibrationMacBothCorrectionPhases", ATTestAltirraLightPenCalibrationMacBothCorrectionPhases },
		{ "Altirra_LightPenCalibrationMacEscapeAndInstanceIsolation", ATTestAltirraLightPenCalibrationMacEscapeAndInstanceIsolation },
		{ "Altirra_LightPenCalibrationMacDestroyDuringNotification", ATTestAltirraLightPenCalibrationMacDestroyDuringNotification },
		{ "Altirra_LightPenCalibrationInputMac", ATTestAltirraLightPenCalibrationInputMac },
		{ "Altirra_LightPenOptionsMacDefaultsSetterInvalidAtomicAndNoReset", ATTestAltirraLightPenOptionsMacDefaultsSetterInvalidAtomicAndNoReset },
		{ "Altirra_LightPenOptionsMacDialogCommandAndArguments", ATTestAltirraLightPenOptionsMacDialogCommandAndArguments },
		{ "Altirra_LightPenOptionsMacPersistenceEmbeddingAndMalformedRead", ATTestAltirraLightPenOptionsMacPersistenceEmbeddingAndMalformedRead },
		{ "Altirra_LightPenOptionsMacCalibrationPersistsCorrection", ATTestAltirraLightPenOptionsMacCalibrationPersistsCorrection },
		{ "Altirra_LightPenSettingsMacStagingCancelAndSteppers", ATTestAltirraLightPenSettingsMacStagingCancelAndSteppers },
		{ "Altirra_LightPenSettingsMacValidationAndApply", ATTestAltirraLightPenSettingsMacValidationAndApply },
		{ "Altirra_LightPenSettingsMacDestroyAndParentClose", ATTestAltirraLightPenSettingsMacDestroyAndParentClose },
		{ "Altirra_FullscreenMacHiddenDeferredLifetimeToolsAndNoReset", ATTestAltirraFullscreenMacHiddenDeferredLifetimeToolsAndNoReset },
		{ "Altirra_FullscreenMacProfilePersistenceMalformedAndEmbedding", ATTestAltirraFullscreenMacProfilePersistenceMalformedAndEmbedding },
		{ "Altirra_FullscreenMacCommandArgumentsAndNoReset", ATTestAltirraFullscreenMacCommandArgumentsAndNoReset },
		{ "Altirra_FullscreenMacAppKitSpacesTransitionsAndRapidRequests", ATTestAltirraFullscreenMacAppKitSpacesTransitionsAndRapidRequests },
		{ "Altirra_FullscreenControllerMacDeferredAndCoalesced", ATTestAltirraFullscreenControllerMacDeferredAndCoalesced },
		{ "Altirra_FullscreenControllerMacFailureBridge", ATTestAltirraFullscreenControllerMacFailureBridge },
		{ "Altirra_FullscreenControllerMacDetachReattachAndCallbackLifetime", ATTestAltirraFullscreenControllerMacDetachReattachAndCallbackLifetime },
		{ "Altirra_KeyboardApplicationMacNativeDispatchAndRelease", ATTestAltirraKeyboardApplicationMacNativeDispatchAndRelease },
		{ "Altirra_KeyboardApplicationMacPhysicalBASIC", ATTestAltirraKeyboardApplicationMacPhysicalBASIC },
		{ "Altirra_KeyboardInputMacNativeNaturalRawRelease", ATTestAltirraKeyboardInputMacNativeNaturalRawRelease },
		{ "Altirra_KeyboardInputMacDirectCookedAndCustomMappings", ATTestAltirraKeyboardInputMacDirectCookedAndCustomMappings },
		{ "Altirra_KeyboardInputMacFunctionConsoleAndBreakRelease", ATTestAltirraKeyboardInputMacFunctionConsoleAndBreakRelease },
		{ "Altirra_KeyboardInputMac1200XLFunctionArrowAndKeypadTranslation", ATTestAltirraKeyboardInputMac1200XLFunctionArrowAndKeypadTranslation },
		{ "Altirra_KeyboardInputMacMappedModifierOverlap", ATTestAltirraKeyboardInputMacMappedModifierOverlap },
		{ "Altirra_KeyboardInputMacProgrammaticIMEAndLifecycle", ATTestAltirraKeyboardInputMacProgrammaticIMEAndLifecycle },
		{ "Altirra_KeyboardOptionsMacCommandsValidationAndNoReset", ATTestAltirraKeyboardOptionsMacCommandsValidationAndNoReset },
		{ "Altirra_KeyboardOptionsMacMapCopyValidationAndIsolation", ATTestAltirraKeyboardOptionsMacMapCopyValidationAndIsolation },
		{ "Altirra_KeyboardOptionsMacProfileRoundTripMalformedAndEmbedding", ATTestAltirraKeyboardOptionsMacProfileRoundTripMalformedAndEmbedding },
		{ "Altirra_KeyboardOptionsMacColdResetShiftPolicy", ATTestAltirraKeyboardOptionsMacColdResetShiftPolicy },
		{ "Altirra_KeyboardSettingsMacGeneratedConfigureControls", ATTestAltirraKeyboardSettingsMacGeneratedConfigureControls },
		{ "Altirra_KeyboardSettingsMacCustomLayoutControlsDisabled", ATTestAltirraKeyboardSettingsMacCustomLayoutControlsDisabled },
		{ "Altirra_KeyboardCustomizeMacParentCloseCancelsLiveSheet", ATTestAltirraKeyboardCustomizeMacParentCloseCancelsLiveSheet },
		{ "Altirra_KeyboardCustomizeMacSelectionAndFileIO", ATTestAltirraKeyboardCustomizeMacSelectionAndFileIO },
		{ "Altirra_KeyboardInputMacPhysicalTranslationBoundaries", ATTestAltirraKeyboardInputMacPhysicalTranslationBoundaries },
		{ "Altirra_KeyboardInputMacCapsLockPulsesAcrossScanModes", ATTestAltirraKeyboardInputMacCapsLockPulsesAcrossScanModes },
		{ "Altirra_KeyboardInputMacCapsLockCustomMapPriorityAndLifetime", ATTestAltirraKeyboardInputMacCapsLockCustomMapPriorityAndLifetime },
		{ "Altirra_KeyboardApplicationMacCapsLockPulsesAndCommandGate", ATTestAltirraKeyboardApplicationMacCapsLockPulsesAndCommandGate },
		{ "Altirra_KeyboardApplicationMacEditorCommandPolicyAndNoReset", ATTestAltirraKeyboardApplicationMacEditorCommandPolicyAndNoReset },
		{ "Altirra_KeyboardShortcutsMacDefaultActionsAndPulsePair", ATTestAltirraKeyboardShortcutsMacDefaultActionsAndPulsePair },
		{ "Altirra_KeyboardShortcutsMacContextAndExtendedKeys", ATTestAltirraKeyboardShortcutsMacContextAndExtendedKeys },
		{ "Altirra_KeyboardShortcutsMacReleaseAfterModifierAndContextChange", ATTestAltirraKeyboardShortcutsMacReleaseAfterModifierAndContextChange },
		{ "Altirra_KeyboardShortcutsMacDownOnlyAndUpOnly", ATTestAltirraKeyboardShortcutsMacDownOnlyAndUpOnly },
		{ "Altirra_KeyboardShortcutsMacReleaseAllAndTableReplacement", ATTestAltirraKeyboardShortcutsMacReleaseAllAndTableReplacement },
		{ "Altirra_KeyboardShortcutsMacDetachAndReentrantRelease", ATTestAltirraKeyboardShortcutsMacDetachAndReentrantRelease },
		{ "Altirra_KeyboardShortcutsMacDriverInputMapPriorityAndTextBypass", ATTestAltirraKeyboardShortcutsMacDriverInputMapPriorityAndTextBypass },
		{ "Altirra_KeyboardShortcutsApplicationMacDefaultDispatchAndModifierRelease", ATTestAltirraKeyboardShortcutsApplicationMacDefaultDispatchAndModifierRelease },
		{ "Altirra_KeyboardShortcutsApplicationMacRemappingNoGuestLeakOrReset", ATTestAltirraKeyboardShortcutsApplicationMacRemappingNoGuestLeakOrReset },
		{ "Altirra_KeyboardShortcutsApplicationMacFocusModeAndDestroyCleanup", ATTestAltirraKeyboardShortcutsApplicationMacFocusModeAndDestroyCleanup },
		{ "Altirra_KeyboardShortcutsApplicationMacLegacySettingsAndPersistenceGate", ATTestAltirraKeyboardShortcutsApplicationMacLegacySettingsAndPersistenceGate },
		{ "Altirra_KeyboardShortcutsApplicationMacHostDispatchCanCloseApplication", ATTestAltirraKeyboardShortcutsApplicationMacHostDispatchCanCloseApplication },
		{ "Altirra_KeyboardCustomizeMacCloseEditorWithPendingAlertAndReopen", ATTestAltirraKeyboardCustomizeMacCloseEditorWithPendingAlertAndReopen },
		{ "Dita_AccelMacPhysicalKeyBoundaries", ATTestDitaAccelMacPhysicalKeyBoundaries },
		{ "Dita_AccelMacExtendedAndKeypadKeys", ATTestDitaAccelMacExtendedAndKeypadKeys },
		{ "Dita_AccelMacFunctionKeyRange", ATTestDitaAccelMacFunctionKeyRange },
		{ "Dita_AccelMacFormatting", ATTestDitaAccelMacFormatting },
		{ "Dita_AccelMacCharacterMappingUsesCurrentLayout", ATTestDitaAccelMacCharacterMappingUsesCurrentLayout },
		{ "Dita_AccelMacCharacterConversionsAreAtomic", ATTestDitaAccelMacCharacterConversionsAreAtomic },
		{ "Dita_AccelMacAlreadyCookedIsPreserved", ATTestDitaAccelMacAlreadyCookedIsPreserved },
		{ "ATNativeUI_AccelEditMacCancelIsAtomic", ATTestNativeUIAccelEditMacCancelIsAtomic },
		{ "ATNativeUI_AccelEditMacBindingSelectionAndUnboundPreselect", ATTestNativeUIAccelEditMacBindingSelectionAndUnboundPreselect },
		{ "ATNativeUI_AccelEditMacPhysicalCaptureAndNextTab", ATTestNativeUIAccelEditMacPhysicalCaptureAndNextTab },
		{ "ATNativeUI_AccelEditMacFilterAndRemove", ATTestNativeUIAccelEditMacFilterAndRemove },
		{ "ATNativeUI_AccelEditMacConflictReassignAndResetSheet", ATTestNativeUIAccelEditMacConflictReassignAndResetSheet },
		{ "ATNativeUI_AccelEditMacCookedIMEAndInvalidText", ATTestNativeUIAccelEditMacCookedIMEAndInvalidText },
		{ "ATNativeUI_AccelEditMacPreselectAndParentClosure", ATTestNativeUIAccelEditMacPreselectAndParentClosure },
		{ "Altirra_ProgressApplicationMacRealCASAndRestoration", ATTestAltirraProgressApplicationMacRealCASAndRestoration },
		{ "Altirra_ProgressApplicationMacCancellationIsTransactionalAndReopens", ATTestAltirraProgressApplicationMacCancellationIsTransactionalAndReopens },
		{ "Altirra_ProgressApplicationMacParentCloseDefersDestruction", ATTestAltirraProgressApplicationMacParentCloseDefersDestruction },
		{ "Altirra_ProgressApplicationMacPreservesHostHandlerAndErrors", ATTestAltirraProgressApplicationMacPreservesHostHandlerAndErrors },
		{ "Altirra_ProgressApplicationMacHiddenAndPanelDisabledEmbedding", ATTestAltirraProgressApplicationMacHiddenAndPanelDisabledEmbedding },
		{ "Altirra_UIProgressMacSynchronousNestedClampAndStatus", ATTestAltirraUIProgressMacSynchronousNestedClampAndStatus },
		{ "Altirra_UIProgressMacCancelAndParentClose", ATTestAltirraUIProgressMacCancelAndParentClose },
		{ "Altirra_UIProgressMacWorkerSuccessAndIndeterminate", ATTestAltirraUIProgressMacWorkerSuccessAndIndeterminate },
		{ "Altirra_UIProgressMacWorkerCancellationAndVisibleError", ATTestAltirraUIProgressMacWorkerCancellationAndVisibleError },
		{ "Altirra_UIProgressMacParentCloseAndReopen", ATTestAltirraUIProgressMacParentCloseAndReopen },
		{ "Altirra_UIProgressMacResetKeepsExplicitParent", ATTestAltirraUIProgressMacResetKeepsExplicitParent },
		{ "Altirra_UIProgressMacSynchronousUpdatePumpsDueTimer", ATTestAltirraUIProgressMacSynchronousUpdatePumpsDueTimer },
		{ "Altirra_KeyboardShortcutsEditorMacAvailabilityArgumentsAndNoReset", ATTestAltirraKeyboardShortcutsEditorMacAvailabilityArgumentsAndNoReset },
		{ "Altirra_KeyboardShortcutsEditorMacCommandCancelIsAtomic", ATTestAltirraKeyboardShortcutsEditorMacCommandCancelIsAtomic },
		{ "Altirra_KeyboardShortcutsEditorMacApplyAndPhysicalDispatchNoReset", ATTestAltirraKeyboardShortcutsEditorMacApplyAndPhysicalDispatchNoReset },
		{ "Altirra_KeyboardShortcutsEditorMacPersistenceAndEmbedding", ATTestAltirraKeyboardShortcutsEditorMacPersistenceAndEmbedding },
		{ "Altirra_KeyboardShortcutsEditorMacParentCloseCancelsStagedChanges", ATTestAltirraKeyboardShortcutsEditorMacParentCloseCancelsStagedChanges },
		{ "Altirra_KeyboardCustomizeMacAvailabilityAndCancelAtomic", ATTestAltirraKeyboardCustomizeMacAvailabilityAndCancelAtomic },
		{ "Altirra_KeyboardCustomizeMacVirtualCaptureAndAcceptNoReset", ATTestAltirraKeyboardCustomizeMacVirtualCaptureAndAcceptNoReset },
		{ "Altirra_KeyboardCustomizeMacCharacterCaptureAndCodecAtomicity", ATTestAltirraKeyboardCustomizeMacCharacterCaptureAndCodecAtomicity },
		{ "NativeUI_MagnifyMac", ATTestNativeUIMagnifyMac },
		{ "VDDisplay_FilteringMac", ATTestVDDisplayFilteringMac },
		{ "Altirra_ApplicationMacBootAndInput", ATTestAltirraApplicationMacBootAndInput },
		{ "Altirra_ApplicationMacControls", ATTestAltirraApplicationMacControls },
		{ "Altirra_ApplicationMacFiles", ATTestAltirraApplicationMacFiles },
		{ "Altirra_ApplicationMacCloseDuringAdvance", ATTestAltirraApplicationMacCloseDuringAdvance },
		{ "Altirra_ApplicationMacTimer", ATTestAltirraApplicationMacTimer },
		{ "Altirra_ApplicationMacSocketLifetime", ATTestAltirraApplicationMacSocketLifetime },
		{ "Altirra_FirmwareMenuMacChoicesAndRefresh", ATTestAltirraFirmwareMenuMacChoicesAndRefresh },
		{ "Altirra_FirmwareMenuMacSelectionAndReset", ATTestAltirraFirmwareMenuMacSelectionAndReset },
		{ "Altirra_FirmwareMenuMacPreferencesAndValidation", ATTestAltirraFirmwareMenuMacPreferencesAndValidation },
		{ "Altirra_FirmwareMenuMacHardwareSwitchAndCancel", ATTestAltirraFirmwareMenuMacHardwareSwitchAndCancel },
		{ "Altirra_FirmwareMenuMacLifecycle", ATTestAltirraFirmwareMenuMacLifecycle },
		{ "Altirra_FirmwareCatalogMacRowsAndFilters", ATTestAltirraFirmwareCatalogMacRowsAndFilters },
		{ "Altirra_FirmwareCatalogMacImportAndEditor", ATTestAltirraFirmwareCatalogMacImportAndEditor },
		{ "Altirra_FirmwareCatalogMacManualCancelAndValidation", ATTestAltirraFirmwareCatalogMacManualCancelAndValidation },
		{ "Altirra_FirmwareCatalogMacBlankConfirmation", ATTestAltirraFirmwareCatalogMacBlankConfirmation },
		{ "Altirra_FirmwareCatalogMacHostInvalidationDuringEditor", ATTestAltirraFirmwareCatalogMacHostInvalidationDuringEditor },
		{ "Altirra_FirmwareCatalogMacRenameDefaultsAndSpecific", ATTestAltirraFirmwareCatalogMacRenameDefaultsAndSpecific },
		{ "Altirra_FirmwareCatalogMacClearAndBuiltins", ATTestAltirraFirmwareCatalogMacClearAndBuiltins },
		{ "Altirra_FirmwareCatalogMacScanAndDetach", ATTestAltirraFirmwareCatalogMacScanAndDetach },
		{ "Altirra_FirmwareCatalogMacAuditAndLifecycle", ATTestAltirraFirmwareCatalogMacAuditAndLifecycle },
		{ "Altirra_FirmwareCatalogApplicationLifecycle", ATTestAltirraFirmwareCatalogApplicationLifecycle },
		{ "Altirra_FirmwareCatalogActiveRemovalAndReset", ATTestAltirraFirmwareCatalogActiveRemovalAndReset },
		{ "Altirra_FirmwareCatalogRetagRepairAndTypedDefault", ATTestAltirraFirmwareCatalogRetagRepairAndTypedDefault },
		{ "Altirra_FirmwareCatalogRenameKeepsMachineState", ATTestAltirraFirmwareCatalogRenameKeepsMachineState },
		{ "Altirra_DebuggerMacBindingAndCommands", ATTestAltirraDebuggerMacBindingAndCommands },
		{ "Altirra_DebuggerMacAssemblerAndHistory", ATTestAltirraDebuggerMacAssemblerAndHistory },
		{ "Altirra_DebuggerMacBreakpointAndStep", ATTestAltirraDebuggerMacBreakpointAndStep },
		{ "Altirra_DebuggerMacMemoryAndWatch", ATTestAltirraDebuggerMacMemoryAndWatch },
		{ "Altirra_DebuggerMacSourceAbsolute", ATTestAltirraDebuggerMacSourceAbsolute },
		{ "Altirra_DebuggerMacSourceRelative", ATTestAltirraDebuggerMacSourceRelative },
		{ "Altirra_DebuggerMacHiddenBreakpoint", ATTestAltirraDebuggerMacHiddenBreakpoint },
		{ "Altirra_DebuggerMacHideAndReopen", ATTestAltirraDebuggerMacHideAndReopen },
		{ "Altirra_DebuggerMacTwoMachines", ATTestAltirraDebuggerMacTwoMachines },
		{ "Altirra_DebuggerMacDestroyDuringOutput", ATTestAltirraDebuggerMacDestroyDuringOutput },
		{ "Altirra_DebuggerMacDestroyDuringRefresh", ATTestAltirraDebuggerMacDestroyDuringRefresh },
		{ "Altirra_DebuggerMacReleaseDuringOutput", ATTestAltirraDebuggerMacReleaseDuringOutput },
		{ "Altirra_DebuggerMacStepOverOut", ATTestAltirraDebuggerMacStepOverOut },
		{ "Altirra_DebuggerMacHiddenTranscript", ATTestAltirraDebuggerMacHiddenTranscript },
		{ "Altirra_DebuggerMacMemoryWrap", ATTestAltirraDebuggerMacMemoryWrap },
		{ "Altirra_DebuggerMacSparseTargets", ATTestAltirraDebuggerMacSparseTargets },
		{ "Altirra_UIStatusMacControls", ATTestAltirraUIStatusMacControls },
		{ "Altirra_UIAudioMacControls", ATTestAltirraUIAudioMacControls },
		{ "Altirra_SimulatorMacBootFrame", ATTestAltirraSimulatorMacBootFrame },
		{ "Altirra_UIAudioMacStereoCapture", ATTestAltirraUIAudioMacStereoCapture },
		{ "Altirra_UIAudioMacRateButtons", ATTestAltirraUIAudioMacRateButtons },
		{ "Altirra_UIAudioMacLifecycle", ATTestAltirraUIAudioMacLifecycle },
		{ "Altirra_UIAudioMacSID", ATTestAltirraUIAudioMacSID },
		{ "Altirra_UIAudioMacChild", ATTestAltirraUIAudioMacChild },
		{ "Altirra_UIAudioMacCloseDuringUpdate", ATTestAltirraUIAudioMacCloseDuringUpdate },
		{ "Altirra_UIStatusMacTimer", ATTestAltirraUIStatusMacTimer },
		{ "Altirra_UIStatusMacSegments", ATTestAltirraUIStatusMacSegments },
		{ "Altirra_UIStatusMacChild", ATTestAltirraUIStatusMacChild },
		{ "Altirra_UIStatusMacCloseDuringUpdate", ATTestAltirraUIStatusMacCloseDuringUpdate },
		{ "Altirra_UIStatusMacReleaseDuringClock", ATTestAltirraUIStatusMacReleaseDuringClock },
		{ "Altirra_DebuggerLogMac", ATTestAltirraDebuggerLogMac },
		{ "NativeUI_WindowProxyMac", ATTestNativeUIWindowProxyMac },
		{ "NativeUI_WindowEventsMac", ATTestNativeUIWindowEventsMac },
#endif
		{ "NativeUI_WindowProxy", ATTestNativeUIWindowProxy },
		{ "NativeUI_WindowLifecycle", ATTestNativeUIWindowLifecycle },
		{ "System_Binary", ATTestSystemBinary },
		{ "System_BitMath", ATTestSystemBitMath },
		{ "System_Cache", ATTestSystemCache },
		{ "System_CommandLine", ATTestSystemCommandLine },
		{ "System_Constexpr", ATTestSystemConstexpr },
		{ "System_CPUAccel", ATTestSystemCPUAccel },
		{ "System_Date", ATTestSystemDate },
		{ "System_Debug", ATTestSystemDebug },
		{ "System_Error", ATTestSystemError },
		{ "System_Event", ATTestSystemEvent },
		{ "System_File", ATTestSystemFile },
		{ "System_FileAsync", ATTestSystemFileAsync },
		{ "System_FileStream", ATTestSystemFileStream },
		{ "System_FileWatcher", ATTestSystemFileWatcher },
		{ "System_FileSys", ATTestSystemFileSys },
		{ "System_Fraction", ATTestSystemFraction },
		{ "System_Hash", ATTestSystemHash },
		{ "System_HalfFloat", ATTestSystemHalfFloat },
		{ "System_Int128", ATTestSystemInt128 },
		{ "System_LinearAlloc", ATTestSystemLinearAlloc },
		{ "System_Math", ATTestSystemMath },
		{ "System_Memory", ATTestSystemMemory },
		{ "System_Process", ATTestSystemProcess },
		{ "System_Registry", ATTestSystemRegistry },
		{ "System_RegistryMemory", ATTestSystemRegistryMemory },
		{ "System_RefCount", ATTestSystemRefCount },
		{ "System_StrUtil", ATTestSystemStrUtil },
		{ "System_Text", ATTestSystemText },
		{ "System_Thread", ATTestSystemThread },
		{ "System_Thunk", ATTestSystemThunk },
		{ "System_Time", ATTestSystemTime },
		{ "System_TLS", ATTestSystemTLS },
		{ "System_VDAlloc", ATTestSystemVDAlloc },
		{ "System_VDFunction", ATTestSystemVDFunction },
		{ "System_VDString", ATTestSystemVDString },
		{ "System_VDSTL", ATTestSystemVDSTL },
		{ "System_VDSTLHash", ATTestSystemVDSTLHash },
		{ "System_VDSTLHashTable", ATTestSystemVDSTLHashTable },
		{ "System_Vectors", ATTestSystemVectors },
		{ "System_Zip", ATTestSystemZip },
	};

	count = sizeof kTests / sizeof kTests[0];
	return kTests;
}
