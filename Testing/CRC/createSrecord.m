% creates srecord file and array file for use in C
% clear workspace
clear
% basic Srecord
filenameS = "basic.srec"
filenameC = "basic.c"
headerText = "hello";
%testData = 49:57;  % "1234567899"

% Srecords and C file arrays willbe generated based on the follow memory structure
% Address - starting address
% Data    - dat array to write (if empty data will be repeat 0:127
% Size    - size to write (if size is greater than length of Data, the values in Data will repeat
Memory(1).Address = 0x40000;
Memory(1).MemorySize = 128;
Memory(1).Data = 0:127;
Memory(1).DataSize = 128;
Memory(1).Crc = 0;
Memory(2).Address = 0x40200;
Memory(2).MemorySize = 512;
Memory(2).Data = [];
Memory(2).DataSize = 0;
Memory(2).Crc = 0;
Memory(3).Address = 0x40600;
Memory(3).MemorySize = 9;
Memory(3).Data = uint8("123456789");
Memory(3).DataSize = 9;
Memory(3).Crc = 0;
Memory(4).Address = 0x40800;
Memory(4).MemorySize = 250;
Memory(4).Data = [];
Memory(4).DataSize = 0;
Memory(4).Crc = 0;


recordMaxDataSize = 16;

fidS = fopen(filenameS,"w");
if (fidS != -1 )
  
  %write headerText, byte count is 16 bit address + length(data) + checkSum
  recordSize = 2 + length(headerText) + 1;
  checkSum = uint32(recordSize);
  fprintf(fidS,"S0%02X0000", recordSize);
  % address is part of the check sum but is 0000 in header
  for i=1:length(headerText);
    checkSum = checkSum + uint32(headerText(i));
    fprintf(fidS,"%02X",uint8(headerText(i)));
  endfor
  checkSum = uint8(bitand(checkSum,0xFF));
  checkSum = bitxor(checkSum,0xFF);
  fprintf(fidS,"%02X\n", checkSum);

  for mblock =1:length(Memory)
    %add data use s2 record with 24 bit address
    startAddress = Memory(mblock).Address;
    memSize = Memory(mblock).MemorySize;
    testData = Memory(mblock).Data;
    arraySize = Memory(mblock).DataSize;
    if (arraySize == 0)
      % empty array set array and size to 128 so it repeats 0:127
      arraySize = 128;
      testData = 0:127;
    endif
    
    currentAddress = startAddress;
    dataIndex = 1;
    while (currentAddress < (startAddress + memSize));
      dataSize = memSize - (currentAddress - startAddress);
      if (dataSize > recordMaxDataSize)
        dataSize = recordMaxDataSize;
      endif
      % S2 record with 24 bit address
      recordSize = 3 + dataSize + 1;
      checkSum = uint32(recordSize);
      % address is part of the check
      for (i=1:6)
        checkSum = checkSum + bitand(bitshift(currentAddress, -8*(6-i),32), 0xFF);
      endfor
      fprintf(fidS,"S2%02X%06X",recordSize,currentAddress);
      for (i=1:dataSize)
        checkSum = checkSum + uint32(testData(dataIndex));
        fprintf(fidS,"%02X",uint8(testData(dataIndex)));
        % note MATLAB/OCTAVE use subscript 1 so add 1 after mod
        dataIndex = mod(dataIndex, arraySize) + 1;
      endfor
      checkSum = uint8(bitand(checkSum,0xFF));
      checkSum = bitxor(checkSum,0xFF);
      fprintf(fidS,"%02X\n", checkSum);
      
      currentAddress = currentAddress + dataSize;
    endwhile
  endfor   % loop over Memory

  %add termination record, 24 bit Address = 0, checkSum = 00
  fprintf(fidS,"S804000000FB\n");
  fclose(fidS);
endif
  
fidC = fopen(filenameC,"w");
if (fidC != -1 )
  fprintf(fidC,"/******* START CODE GENERATE BY OCTAVE SCRIPT *********/ \n");

  %write header
  fprintf(fidC,"char * headerText = \" %s\";\n", headerText);

  %write out data arrays
  for mblock=1:length(Memory)
    testData = Memory(mblock).Data;
    testDataSize = Memory(mblock).DataSize;
    if (isempty(Memory(mblock).Data)) 
      fprintf(fidC,"uint8_t* recordData%d = NULL;\n\n", mblock);
      % compute expected crc
      testData=mod(0:(Memory(mblock).MemorySize-1), 128);
      Memory(mblock).Crc = crc32_mod(testData);
      if (mblock == 1)
        [crcOverall crcStateOverall] = crc32_mod(testData);
      else
        [crcOverall crcStateOverall] = crc32_mod(testData, crcStateOverall);
      endif
    else
      fprintf(fidC,"uint8_t recordData%d[] = { \n", mblock);
      for i=1:length(testData)
        fprintf(fidC,"0x%02X",testData(i));
        if (i == length(testData))
          fprintf(fidC,"};\n\n");
        elseif (bitand(i,0x0F) == 0)
          fprintf(fidC,",\n");
        else
          fprintf(fidC,", ");
        endif
      endfor
      % do CRC
      if (testDataSize > Memory(mblock).MemorySize)
        testDataSize = Memory(mblock).MemorySize;
      endif
      TotalData = testDataSize;
      [crc crcState] = crc32_mod(testData(1:testDataSize));
      if (mblock == 1)
        [crcOverall crcStateOverall] = crc32_mod(testData(1:testDataSize));
      else
        [crcOverall crcStateOverall] = crc32_mod(testData(1:testDataSize), crcStateOverall);
      endif
      % Handle when dataSize is less than MemorySize
      while (TotalData < Memory(mblock).MemorySize)
        TotalData =  TotalData + memory(mblock).DataSize;
        if TotalData > Memory(mblock).MemorySize
          testDataSize = testDataSize - (TotalData - Memory(mblock).MemorySize)
        endif
        range = mod(start:testDataSize, Memory(mblock).DataSize)
        [crc crcState] = crc32_mod(testData(1:testDataSize),crcState);
        [crcOverall crcStateOverall] = crc32_mod(testData(1:testDataSize), crcStateOverall);
      endwhile
      
      Memory(mblock).Crc = crc;
    endif  % if empty
  endfor 

  % print out memory structure
  fprintf(fidC,"\ntypedef struct {\n");
  fprintf(fidC,"  uint32_t  Address;\n");
  fprintf(fidC,"  uint32_t  MemorySize;\n");
  fprintf(fidC,"  uint8_t * Data;\n");
  fprintf(fidC,"  uint32_t  DataSize;\n");
  fprintf(fidC,"  uint32_t  Crc;\n");
  fprintf(fidC,"} MemoryBlocks_t;\n\n");
  
  fprintf(fidC,"MemoryBlocks_t memoryBlocks[] = {\n");
  for mblock=1:length(Memory)
    fprintf(fidC,"{ 0x%04X,\n", Memory(mblock).Address);
    fprintf(fidC,"  %d,\n", Memory(mblock).MemorySize);
    if (isempty(Memory(mblock).Data)) 
      fprintf(fidC,"  NULL,\n");
    else
      fprintf(fidC,"  recordData%d,\n", mblock);
    endif
    fprintf(fidC,"  %d,\n", Memory(mblock).DataSize);
    fprintf(fidC,"  0x%04X},\n", Memory(mblock).Crc);
  endfor
  fprintf(fidC,"};\n\n");
  
  fprintf(fidC,"uint32_t overallcrc = 0x%04X;\n\n", crcOverall);
  
  fprintf(fidC,"#define NUM_MEMORY_BLOCKS %d\n\n",length(Memory));
  fprintf(fidC,"/******* END CODE GENERATE BY OCTAVE SCRIPT *********/ \n");
  fclose(fidC);
endif




