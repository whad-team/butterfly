#include "dot15d4controller.h"
#include "../core.h"

static uint8_t SYMBOL_TO_CHIP_MAPPING[16][4] = {
	{0x60, 0x77,0xae, 0x6c},
	{0x4e,0x07,0x7a,0xe6},
	{0x2c,0xe0,0x77,0xae},
	{0x26,0xce,0x07,0x7a},
	{0x6e,0x6c,0xe0,0x77},
	{0x3a,0xe6,0xce,0x07},
	{0x77,0xae,0x6c,0xe0},
	{0x07,0x7a,0xe6,0xce},
	{0x1f,0x88,0x51,0x93},
	{0x31,0xf8,0x85,0x19},
	{0x53,0x1f,0x88,0x51},
	{0x59,0x31,0xf8,0x85},
	{0x11,0x93,0x1f,0x88},
	{0x45,0x19,0x31,0xf8},
	{0x08,0x51,0x93,0x1f},
	{0x78,0x85,0x19,0x31},
};

int Dot15d4Controller::channelToFrequency(int channel) {
	return 5+5*(channel-11);
}

void Dot15d4Controller::onMatch(uint8_t *buffer, size_t size) {

}

Dot15d4Controller::Dot15d4Controller(Radio *radio) : Controller(radio) {
	this->channel = 11;
	this->autoAcknowledgement = false;
	this->controllerState = RECEIVING;
	this->shortAddress = 0xFFFF;
	this->extendedAddress = 0x1122334455667788;

	this->syncTimer = NULL;
	this->sendTimer = NULL;

	this->known_link = false;

	this->network = tsch::Network();
}

tsch::Network* Dot15d4Controller::getNetwork() {
    return &(this->network);
}

void Dot15d4Controller::setShortAddress(uint16_t shortAddress) {
	this->shortAddress = shortAddress;
}

void Dot15d4Controller::setExtendedAddress(uint64_t extendedAddress) {
	this->extendedAddress = extendedAddress;
}

void Dot15d4Controller::setAutoAcknowledgement(bool enable) {
	this->autoAcknowledgement = enable;
}

int Dot15d4Controller::getChannel() {
    return this->channel;
}

void Dot15d4Controller::setChannel(int channel) {
    this->channel = channel;
    this->radio->fastFrequencyChange(Dot15d4Controller::channelToFrequency(channel),channel);
}

void Dot15d4Controller::send(uint8_t *data, size_t size, bool raw) {
	if (this->attackStatus.attack == DOT15D4_ATTACK_CORRECTION) {
		//Core::instance->getLinkModule()->sendSignalToSlave(STOP_SLAVE_RADIO);
		this->setNativeConfiguration();
		this->radio->send(data,size,Dot15d4Controller::channelToFrequency(this->channel), 0x00);
		nrf_delay_us((size+6)*8*1000/250);
		this->setWazabeeConfiguration();
		//Core::instance->getLinkModule()->sendSignalToSlave(START_SLAVE_RADIO);
	}
	else if (raw) {
		this->setRawConfiguration();
		this->radio->send(data,size,Dot15d4Controller::channelToFrequency(this->channel), 0x00);
		nrf_delay_us((size+6)*8*1000/250);
		this->setNativeConfiguration();

	}
	else {
		this->setNativeConfiguration();
		this->radio->send(data,size,Dot15d4Controller::channelToFrequency(this->channel), 0x00);
		nrf_delay_us((size+6)*8*1000/250);
	}
}

void Dot15d4Controller::setJammerConfiguration() {
	uint8_t preamble[] = {0xe0, 0x77, 0xae, 0x6c};
  this->radio->setPreamble(preamble,4);
	this->radio->setPrefixes();
  this->radio->setMode(MODE_JAMMER);
  this->radio->setFastRampUpTime(false);
  this->radio->setEndianness(BIG);
  this->radio->setTxPower(POS8_DBM);
  this->radio->disableRssi();
  this->radio->setPhy(BLE_2MBITS);
  this->radio->setHeader(0,0,0);
  this->radio->setWhitening(NO_WHITENING);
  this->radio->setWhiteningDataIv(0);
	this->radio->disableJammingPatterns();
  this->radio->setCrc(NO_CRC);
  this->radio->setCrcSkipAddress(true);
  this->radio->setCrcSize(3);
  this->radio->setCrcInit(0x000000);
  this->radio->setCrcPoly(0x000000);
  this->radio->setPayloadLength(0);
  this->radio->setInterFrameSpacing(0);
  this->radio->setExpandPayloadLength(0);
	this->radio->setJammingInterval(30000); // prevent jamming the same packet multiple times
  this->radio->setFrequency(Dot15d4Controller::channelToFrequency(this->channel));
  this->radio->reload();
}

void Dot15d4Controller::setWazabeeConfiguration() {
  this->radio->setPreamble(SYMBOL_TO_CHIP_MAPPING[0],4);
	this->radio->setPrefixes();
  this->radio->setMode(MODE_NORMAL);
  this->radio->setFastRampUpTime(true);
  this->radio->setEndianness(BIG);
  this->radio->setTxPower(POS8_DBM);
  this->radio->disableRssi();
  this->radio->setPhy(DOT15D4_WAZABEE);
  this->radio->setHeader(0,0,0);
  this->radio->setWhitening(NO_WHITENING);
  this->radio->setWhiteningDataIv(0);
	this->radio->disableJammingPatterns();
  this->radio->setCrc(NO_CRC);
  this->radio->setCrcSkipAddress(true);
  this->radio->setCrcSize(3);
  this->radio->setCrcInit(0x000000);
  this->radio->setCrcPoly(0x000000);
  this->radio->setPayloadLength(255);
  this->radio->setInterFrameSpacing(0);
  this->radio->setExpandPayloadLength(255);
  this->radio->setFrequency(Dot15d4Controller::channelToFrequency(this->channel));
  this->radio->reload();
}

void Dot15d4Controller::setNativeConfiguration() {
	this->radio->setPrefixes();
  this->radio->setMode(MODE_NORMAL);
  this->radio->setFastRampUpTime(true);
  this->radio->setTxPower(POS8_DBM);
  this->radio->enableRssi();
	this->radio->setEndianness(LITTLE);
  this->radio->setPhy(DOT15D4_NATIVE);
	this->radio->disableJammingPatterns();
  this->radio->setCrc(HARDWARE_CRC);
  this->radio->setCrcSkipAddress(false);
  this->radio->setCrcSize(2);
  this->radio->setCrcInit(0x0000);
  this->radio->setCrcPoly(0x11021);
  this->radio->setPayloadLength(255);
  //this->radio->setInterFrameSpacing(0);
  //this->radio->setExpandPayloadLength(255);
  this->radio->setFrequency(Dot15d4Controller::channelToFrequency(this->channel));
  this->radio->reload();
}


void Dot15d4Controller::setEnergyDetectionConfiguration() {
	this->radio->setPrefixes();
  this->radio->setMode(MODE_ENERGY_DETECTION);
  this->radio->setFastRampUpTime(true);
  this->radio->setTxPower(POS0_DBM);
  this->radio->disableRssi();
	this->radio->setEndianness(LITTLE);
  this->radio->setPhy(DOT15D4_NATIVE);
	this->radio->disableJammingPatterns();
  this->radio->setCrc(NO_CRC);
  this->radio->setCrcSkipAddress(false);
  this->radio->setCrcSize(2);
  this->radio->setCrcInit(0x0000);
  this->radio->setCrcPoly(0x11021);
  this->radio->setPayloadLength(0);
  this->radio->setInterFrameSpacing(0);
  this->radio->setExpandPayloadLength(0);
  this->radio->setFrequency(Dot15d4Controller::channelToFrequency(this->channel));
  this->radio->reload();

}

void Dot15d4Controller::setRawConfiguration() {
	this->radio->setPrefixes();
  this->radio->setMode(MODE_NORMAL);
  this->radio->setFastRampUpTime(true);
  this->radio->setTxPower(POS8_DBM);
  this->radio->disableRssi();
	this->radio->setEndianness(LITTLE);
  this->radio->setPhy(DOT15D4_NATIVE);
	this->radio->disableJammingPatterns();
  this->radio->setCrc(NO_CRC);
  this->radio->setCrcSkipAddress(false);
  this->radio->setCrcSize(2);
  this->radio->setCrcInit(0x0000);
  this->radio->setCrcPoly(0x11021);
  this->radio->setPayloadLength(255);
  //this->radio->setInterFrameSpacing(0);
  //this->radio->setExpandPayloadLength(255);
  this->radio->setFrequency(Dot15d4Controller::channelToFrequency(this->channel));
  this->radio->reload();
}

void Dot15d4Controller::start() {
	this->started = true;
	if (this->controllerState == RECEIVING) {
		this->setNativeConfiguration();
	}
	else if (this->controllerState == ENERGY_DETECTION_SCANNING) {
		this->setEnergyDetectionConfiguration();
	}
}
void Dot15d4Controller::enterReceptionMode() {
	this->controllerState = RECEIVING;
	if (this->started) this->setNativeConfiguration();
}

void Dot15d4Controller::enterEDScanMode() {
	this->controllerState = ENERGY_DETECTION_SCANNING;
	if (this->started) this->setEnergyDetectionConfiguration();
}

void Dot15d4Controller::stop() {
	this->started = false;
    this->radio->disable();

    if (this->syncTimer != NULL) {
        this->syncTimer->stop();
		this->syncTimer->release();
		this->syncTimer = NULL;
    }
    if (this->sendTimer != NULL) {
        this->sendTimer->stop();
		this->sendTimer->release();
		this->sendTimer = NULL;
    }
    
	this->getNetwork()->reset();
    
    this->known_link = false;
}


void Dot15d4Controller::startAttack(Dot15d4Attack attack) {
	this->attackStatus.attack = attack;
	if (attack == DOT15D4_ATTACK_NONE) {
		this->setNativeConfiguration();
		this->attackStatus.running = false;
		this->attackStatus.successful = false;
	}
	else if (attack == DOT15D4_ATTACK_JAMMING) {
		this->setJammerConfiguration();
		this->attackStatus.running = true;
		this->attackStatus.successful = false;
	}
	else if (attack == DOT15D4_ATTACK_CORRECTION) {
		this->setWazabeeConfiguration();
		this->attackStatus.running = true;
		this->attackStatus.correctorMode = true;
		this->attackStatus.successful = false;
	}
}


Dot15d4Packet* Dot15d4Controller::wazabeeDecoder(uint8_t *buffer, uint8_t size,uint32_t timestamp, CrcValue crcValue, uint8_t rssi) {
	Dot15d4Source source = RECEIVER;
	// buffer of Zigbee symbols
	uint8_t output_buffer[50];
	// index of the current Zigbee symbol
	int index = 0;
	// indicator of current 4 bits position (1 = 4 MSB, 0 = 4 LSB)
	int part = 0;
	// indicator of start frame delimiter
	int sfd = 0;
	// Hamming distance
	int hamming_dist = 0;
	// Thresold Hamming distance
	int hamming_thresold = 6;

	// Reset output buffer
	for (int i=0;i<50;i++) output_buffer[i] = 0;
	// Align the buffer with the SFD
	hamming_dist = 32;
	while (hamming_dist > hamming_thresold) {
		hamming_dist = hamming(buffer,SYMBOL_TO_CHIP_MAPPING[0]);
		if (hamming_dist > hamming_thresold) {
			shift_buffer(buffer,size);
		}
	}
	hamming_dist = 0;
	int minimum = 0;
	int minimum_sym = 0;
	int tolerance = 3;
	while (hamming_dist <= hamming_thresold) {
		int symbol = -1;
		// Compute the hamming distance for every zigbee symbol
		minimum = 32;
		minimum_sym = -1;
		for (int i=0;i<16;i++) {
			hamming_dist = hamming(buffer,SYMBOL_TO_CHIP_MAPPING[i]);
			if (hamming_dist <= minimum) {
				minimum_sym = i;
				minimum = hamming_dist;
			}
		}
		if (minimum_sym != -1) {
			if (minimum <= hamming_thresold) {
				symbol = minimum_sym;
				hamming_dist = minimum;
			}
			else if (tolerance > 0 || (index <= 2)) {
				tolerance--;
				symbol = minimum_sym;
				hamming_dist = 0;
			}
			else {
				symbol = -1;
				hamming_dist = 32;
			}
		}

		// If a zigbee symbol has been found ...
		if (symbol != -1) {
			// If it matches the SFD next symbol, start the frame decoding
			if (sfd == 0 && symbol != 0) {
				sfd = 1;
			}

			// If we are in the frame decoding state ...
			if (sfd == 1) {
				// Fill the output buffer with the selected symbol
				output_buffer[index] |= (symbol & 0x0F) << 4*part;

				// Select the next 4 bits free space in the output buffer
				part = part == 1 ? 0 : 1;
				if (part == 0) index++;
			}
			// Shift the buffer (31 bits shift)
			for (int i=0;i<32;i++) shift_buffer(buffer,size);
		}
	}
	CrcValue fcsValue;
	if (check_fcs_dot15d4(output_buffer,output_buffer[1]+2) && (output_buffer[1]+2 == index)) {
		fcsValue.validity = VALID_CRC;
		fcsValue.value = (bytewise_bit_swap(output_buffer[output_buffer[1]]) << 8) | bytewise_bit_swap(output_buffer[output_buffer[1]+1]);
	}
	else {
		fcsValue.validity = INVALID_CRC;
	}
	if (this->attackStatus.correctorMode && fcsValue.validity == INVALID_CRC) {
		// Enter correction mode
		if (output_buffer[0] != 0xA7) output_buffer[0] = 0xA7;
		// Correct size
		bool corrected = false;
		for (int i=0;i<index;i++) {
			output_buffer[1] = i;
			if (calculate_fcs_dot15d4(output_buffer,i+2) == ((output_buffer[i]) | (output_buffer[i+1]<<8))) {
				corrected = true;
				break;
			}
		}
		if (corrected) {
			fcsValue.validity = VALID_CRC;
			fcsValue.value = (bytewise_bit_swap(output_buffer[output_buffer[1]]) << 8) | bytewise_bit_swap(output_buffer[output_buffer[1]+1]);
			source = CORRECTOR;
		}
	}
	return new Dot15d4Packet(output_buffer+1,output_buffer[1]+1-2,timestamp,source,this->channel, rssi, fcsValue, rssi);
}

/* Time-slotted Channel Hopping related commands */
bool Dot15d4Controller::isTSCHEnabled() {
	return this->tsch;
}

void Dot15d4Controller::configureTSCH(bool enable) {	
	this->tsch = enable;

	if (enable) {
		bsp_board_led_on(0);
		bsp_board_led_on(1);
	}
	else {
		bsp_board_led_off(0);
		bsp_board_led_off(1);
	}
}

void Dot15d4Controller::sendJammingReport(uint32_t timestamp) {
    /* Craft a jammed notification. */
    whad::NanoPbMsg *notification = new whad::dot15d4::Jammed(timestamp);

    /* Queue notification. */
    Core::instance->pushMessageToQueue(notification);

    /* Free notification wrapper. */
    delete notification;
}

void Dot15d4Controller::scheduleFrameTx(uint64_t asn, uint8_t* frame, size_t size, uint32_t wait_offset, bool asap) {
    if (this->txTaskCount >= MAX_TX_TASKS) {
        return;
    }

    this->txQueue[this->txTaskCount].target_asn = asn;
    this->txQueue[this->txTaskCount].buffer_size = size;
	this->txQueue[this->txTaskCount].wait_offset = wait_offset;
    this->txQueue[this->txTaskCount].send_asap = asap;
    memcpy(this->txQueue[this->txTaskCount].buffer, frame, size);
    
    this->txTaskCount++;
}

void Dot15d4Controller::checkAndExecuteTx(uint64_t current_slot) {
    for (int i = this->txTaskCount - 1; i >= 0; i--) {
        
        if ((this->txQueue[i].send_asap) || (this->txQueue[i].target_asn == current_slot)) {
            
			this->txTmpBufferSize = this->txQueue[i].buffer_size;
			memcpy(this->txTmpBuffer, this->txQueue[i].buffer, this->txQueue[i].buffer_size);
			

			if (this->sendTimer == NULL) {
				this->sendTimer = TimerModule::instance->getTimer();
			}
			else {	
				this->sendTimer->stop();
				this->sendTimer->release();
				this->sendTimer = NULL;
				this->sendTimer = TimerModule::instance->getTimer();
			}

			this->sendTimer->setMode(SINGLE_SHOT);
			int32_t offset = this->txQueue[i].wait_offset;
			
			if (offset <= 200) {
				this->sendNow();
				this->sendTimer->stop();
				this->sendTimer->release();
				this->sendTimer = NULL;
			}
			else {
				this->sendTimer->setCallback((ControllerCallback)&Dot15d4Controller::sendNow, this);
				this->sendTimer->update(offset); // TsTxOffset handled from Host
				this->sendTimer->start();
			}
			//this->send(this->txQueue[i].buffer, this->txQueue[i].buffer_size, false);
            
			if (i < this->txTaskCount - 1) {
                this->txQueue[i] = this->txQueue[this->txTaskCount - 1];
            }
            this->txTaskCount--;
            break; 
        }

		else if (this->txQueue[i].target_asn < current_slot) {
            if (i < this->txTaskCount - 1) {
                this->txQueue[i] = this->txQueue[this->txTaskCount - 1];
            }
            this->txTaskCount--;
        }
    }
}

void Dot15d4Controller::sendNow() {
	bsp_board_led_invert(0);
	this->radio->send(
		this->txTmpBuffer, 
		this->txTmpBufferSize, 
		Dot15d4Controller::channelToFrequency(this->channel),
		0x00
	);
	nrf_delay_us((this->txTmpBufferSize + 4 + 2) * 32);
}

bool Dot15d4Controller::frequencyHop() {
    if (!this->isTSCHEnabled()) return false;
    
    uint32_t timestamp = this->syncTimer->getLastTimestamp();
    this->getNetwork()->setStartOfSlotTimestamp(timestamp);

	this->getNetwork()->setAsn(this->getNetwork()->getAsn() + 1);
    
    if (this->getNetwork()->getChannelMap() == 0) return true;

    int channelOffset = this->getNetwork()->getChannelOffset();
    if (channelOffset != CHANNEL_OFFSET_NOT_DEFINED) {
        uint32_t numChannels = this->getNetwork()->getNumberOfActiveChannels();
        uint32_t channelIndex = (this->getNetwork()->getAsn() + channelOffset) % numChannels;
        
        int activeChannel = 11 + this->getNetwork()->getActiveChannel(channelIndex);
        
        if (this->getChannel() != activeChannel) {
            this->setChannel(activeChannel);     
        }
		this->known_link = true;
    }
	else {
        if ((uint32_t)(this->getChannel()) != this->getNetwork()->getDefaultChannel()) {
            this->setChannel(this->getNetwork()->getDefaultChannel());           
        }
		this->known_link = false;
    }

	this->checkAndExecuteTx(this->getNetwork()->getAsn());
	return true;
}

bool Dot15d4Controller::handleTSCHSynchronisation(Dot15d4Packet* pkt, uint32_t timestamp) {
	if (!this->isTSCHEnabled() || pkt == NULL) return false;

	uint64_t timeslotDuration = 10000;
	
	if (pkt->isWiHARTAdvertisement()) {
		if (
			(pkt->extractPanId() == this->getNetwork()->getPanId()) || 
			(this->getNetwork()->getPanId() == 0)
			)
		{
			uint64_t advAsn = pkt->extractASN();

			if (this->syncTimer == NULL) {
				this->syncTimer = TimerModule::instance->getTimer();
				this->syncTimer->setMode(REPEATED);
				this->syncTimer->setCallback((ControllerCallback)&Dot15d4Controller::frequencyHop, this);
				
				this->getNetwork()->setDefaultChannel(this->getChannel());
				this->getNetwork()->setPanId(pkt->extractPanId());
				this->getNetwork()->setAsn(advAsn);
				this->syncTimer->update(timeslotDuration, timestamp - TsTxOffset);
				this->syncTimer->start();
				
				this->getNetwork()->setStartOfSlotTimestamp(timestamp - TsTxOffset);
			} else {
				this->getNetwork()->setAsn(advAsn);
				this->syncTimer->update(timeslotDuration, timestamp - TsTxOffset);
				this->getNetwork()->setLastSync(timestamp, pkt->extractASN());
			}
		}
	}
	else {
		if (this->known_link && !pkt->isWiHARTAcknowledgement()) {
			this->getNetwork()->setLastSync(timestamp, pkt->extractASN());
		}

	}

	uint32_t localStartOfSlot = this->getNetwork()->getStartOfSlotTimestamp();

	pkt->setTSCHMetadata(
		this->getNetwork()->getAsn(),
		localStartOfSlot,
		timeslotDuration,
		Dot15d4Controller::channelToFrequency(this->channel),
		this->getNetwork()->getNumberOfActiveChannels(),
		5000000
	);
	
	return true;
}


void Dot15d4Controller::scheduleAckTransmission(uint32_t delay) {
    if (this->sendTimer == NULL) {
        this->sendTimer = TimerModule::instance->getTimer();
    }
    else {
        this->sendTimer->stop();
        this->sendTimer->release();
        this->sendTimer = TimerModule::instance->getTimer();
    }

    this->sendTimer->setMode(SINGLE_SHOT);
    this->sendTimer->setCallback(
        (ControllerCallback)&Dot15d4Controller::sendNow, this
    );
    this->sendTimer->update(delay);
    this->sendTimer->start();
}


void Dot15d4Controller::handleAutoAcknowledgement(Dot15d4Packet* pkt, uint32_t timestamp) {
    if (!this->autoAcknowledgement) {
        return;
    }

    Dot15d4AddressMode mode = pkt->extractDestinationAddressMode();

    bool isShortAddress =
        mode == ADDR_SHORT &&
        pkt->extractShortDestinationAddress() != 0xFFFF &&
        pkt->extractShortDestinationAddress() == this->shortAddress;

    bool isExtendedAddress =
        mode == ADDR_EXTENDED &&
        pkt->extractExtendedDestinationAddress() == this->extendedAddress;

    if (!isShortAddress && !isExtendedAddress) {
        return;
    }

	// Wireless Hart auto acknowledgement feature
    if (this->isTSCHEnabled() &&
        this->getNetwork()->getPanId() != 0 &&
        pkt->isWiHARTData()) {

        uint8_t useNwkKey = pkt->extractWiHARTDLspecifier() & 0x8;

        const uint8_t* key = (
            network.isNetworkKeySet() && useNwkKey ?
            network.getNetworkKey() :
            tsch::WELL_KNOWN_KEY
        );

		// Generate nonce = ASN + 0 + shortaddr
        uint8_t nonce[13];
        uint64_t asn = this->getNetwork()->getAsn();

        nonce[0] = (asn >> 32) & 0xff;
        nonce[1] = (asn >> 24) & 0xff;
        nonce[2] = (asn >> 16) & 0xff;
        nonce[3] = (asn >> 8) & 0xff;
        nonce[4] = asn & 0xff;

        int16_t time_adj = timestamp -
            this->getNetwork()->getStartOfSlotTimestamp() -
            TsTxOffset - 1400;

        uint8_t ack[26] = {};
        uint8_t ackSize;

        if (isShortAddress) {
            nonce[5] = 0;
            nonce[6] = 0;
            nonce[7] = 0;
            nonce[8] = 0;
            nonce[9] = 0;
            nonce[10] = 0;
            nonce[11] = (this->shortAddress >> 8) & 0xff;
            nonce[12] = this->shortAddress & 0xff;

            ack[0] = 19;
            ack[1] = 0x41;
            ack[2] = 0x88;
            ack[3] = pkt->extractSequenceNumber();
            ack[4] = this->getNetwork()->getPanId() & 0xff;
            ack[5] = (this->getNetwork()->getPanId() >> 8) & 0xff;
            ack[6] = pkt->extractShortSourceAddress() & 0xff;
            ack[7] = (pkt->extractShortSourceAddress() >> 8) & 0xff;
            ack[8] = this->shortAddress & 0xff;
            ack[9] = (this->shortAddress >> 8) & 0xff;
            ack[10] = 0x20 | useNwkKey;
            ack[11] = 0x00;
            ack[12] = (time_adj >> 8) & 0xff;
            ack[13] = time_adj & 0xff;

            ccm_star_mic(key, nonce, &ack[1], 13, &ack[14]);

            ackSize = 18;
        }
        else {
            nonce[5] = (this->extendedAddress >> 56) & 0xff;
            nonce[6] = (this->extendedAddress >> 48) & 0xff;
            nonce[7] = (this->extendedAddress >> 40) & 0xff;
            nonce[8] = (this->extendedAddress >> 32) & 0xff;
            nonce[9] = (this->extendedAddress >> 24) & 0xff;
            nonce[10] = (this->extendedAddress >> 16) & 0xff;
            nonce[11] = (this->extendedAddress >> 8) & 0xff;
            nonce[12] = this->extendedAddress & 0xff;

            ack[0] = 25;
            ack[1] = 0x41;
            ack[2] = 0xe8;
            ack[3] = pkt->extractSequenceNumber();
            ack[4] = this->getNetwork()->getPanId() & 0xff;
            ack[5] = (this->getNetwork()->getPanId() >> 8) & 0xff;
            ack[6] = pkt->extractShortSourceAddress() & 0xff;
            ack[7] = (pkt->extractShortSourceAddress() >> 8) & 0xff;

            ack[8] = this->extendedAddress & 0xff;
            ack[9] = (this->extendedAddress >> 8) & 0xff;
            ack[10] = (this->extendedAddress >> 16) & 0xff;
            ack[11] = (this->extendedAddress >> 24) & 0xff;
            ack[12] = (this->extendedAddress >> 32) & 0xff;
            ack[13] = (this->extendedAddress >> 40) & 0xff;
            ack[14] = (this->extendedAddress >> 48) & 0xff;
            ack[15] = (this->extendedAddress >> 56) & 0xff;

            ack[16] = 0x20 | useNwkKey;
            ack[17] = 0x00;
            ack[18] = (time_adj >> 8) & 0xff;
            ack[19] = time_adj & 0xff;

            ccm_star_mic(key, nonce, &ack[1], 19, &ack[20]);

            ackSize = 24;
        }

        memset(this->txTmpBuffer, 0, MAX_DOT15D4_SIZE);
        memcpy(this->txTmpBuffer, ack, ackSize);
        this->txTmpBufferSize = ackSize;

        this->scheduleAckTransmission(400);
    }

	// Zigbee auto acknowldement feature
    else if (pkt->extractAcknowledgmentRequest()) {
        nrf_delay_us(5 * (4 * 1000 / 250));

        uint8_t ack_packet[4] = {
            5, 0x02, 0x00, pkt->extractSequenceNumber()
        };

        this->radio->send(
            ack_packet, 4,
            Dot15d4Controller::channelToFrequency(this->channel),
            0x00
        );

        nrf_delay_us((4 + 6) * 8 * 1000 / 250);
    }
}

void Dot15d4Controller::onReceive(uint32_t timestamp, uint8_t size, uint8_t *buffer, CrcValue crcValue, uint8_t rssi) {
	Dot15d4Packet* pkt = NULL;

	if (this->attackStatus.attack == DOT15D4_ATTACK_CORRECTION && this->attackStatus.running) {
		pkt = this->wazabeeDecoder(buffer,size,timestamp, crcValue, rssi);
	}
	else {
		uint8_t lqi = buffer[buffer[0]-1];

        /* Flip Dot15d4 FCS bytes. */
        crcValue.value = ((crcValue.value & 0xff00) >> 8) | ((crcValue.value & 0xff) << 8);

		pkt = new Dot15d4Packet(buffer,1+buffer[0]-2,timestamp,RECEIVER,this->channel,rssi,crcValue, (uint8_t)(lqi > 63 ? 255 : lqi*4));
	}

	if (this->isTSCHEnabled()) {
		this->handleTSCHSynchronisation(pkt, timestamp);
	}

	if (pkt != NULL) {
		this->addPacket(pkt);

		if (this->autoAcknowledgement) {
			        this->handleAutoAcknowledgement(pkt, timestamp);
		}
		delete pkt;
	}
}

void Dot15d4Controller::onJam(uint32_t timestamp) {
		if (this->attackStatus.attack == DOT15D4_ATTACK_JAMMING) {
			this->attackStatus.successful = true;
			this->sendJammingReport(timestamp);
		}
}

void Dot15d4Controller::onEnergyDetection(uint32_t timestamp, uint8_t value) {
    /* Craft a energy detection notification. */
    whad::NanoPbMsg *notification = new whad::dot15d4::EnergySample(timestamp, value);

    /* Enqueue message. */
	Core::instance->pushMessageToQueue(notification);

    /* Free notification wrapper. */
    delete notification;
}
