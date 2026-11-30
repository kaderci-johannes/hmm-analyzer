#pragma once

#include "TString.h"
#include "TChain.h"

#include <fstream>
#include <string>
#include <iostream>
#include <stdexcept>

#include <TError.h>

namespace analysis
{
	namespace processing
	{
		class Streamer
		{
			public:
				Streamer() : _inputname(""), _tpathname(""), _chain(NULL)
				{}
				Streamer(std::string const& inputname, 
					std::string const& tpathname):
					_inputname(inputname), _tpathname(tpathname)
				{
					_chain = new TChain(_tpathname.c_str());
				}
				virtual ~Streamer() {}

				void chainup();
				void chainup(std::string const& inputname, 
					std::string const& tpathname);

				std::string			_inputname;
				std::string			_tpathname;
				TChain				*_chain;
		};
	}
}

namespace analysis
{
	namespace processing
	{
		inline void Streamer::chainup(std::string const& inputname, 
			std::string const& tpathname)
		{
			_inputname = inputname;
			_tpathname = tpathname;
			_chain = new TChain(_tpathname.c_str());
			chainup();
		}

		inline void Streamer::chainup(){
			if(_chain == nullptr){
				throw std::runtime_error("TChain is not initialized!");
			}
			std::cout << "### Chaining all the data files" << std::endl;
			std::ifstream input(_inputname);

			if (!input.is_open()){
				throw std::runtime_error(
					"Failed to open input list: " + _inputname
				);
			}

			const Int_t previousErrorLevel = gErrorIgnoreLevel;
			for(std::string line; std::getline(input, line); ){
				gErrorIgnoreLevel = kError;
				const Long64_t nEntriesBefore = _chain->GetEntries();
				bool isNotRead = (_chain->Add(TString(line.c_str()), 0) == 0);
				const Long64_t nEntriesAfter = _chain->GetEntries();
				gErrorIgnoreLevel = previousErrorLevel;

				if(isNotRead){
					throw std::runtime_error("Failed to read file: " + line);
				}
				if(nEntriesAfter == nEntriesBefore){
					throw std::runtime_error("File contains zero events: " + line);
				}
			}

			if(input.bad()){
				throw std::runtime_error(
					"Error while reading input list: " + _inputname
				);
			}

			gErrorIgnoreLevel = kError;
			Long64_t Ent = _chain->GetEntries();
			Int_t nFile = _chain->GetNtrees();
			gErrorIgnoreLevel = previousErrorLevel;
			if(Ent<=0){
				throw std::invalid_argument("Invalid list file or no events!");
			}
			std::cout << std::endl << "### Total Files   = " << nFile << endl << "### Total Entries = " << Ent
				<< "\n\n";
		}
	}
}
