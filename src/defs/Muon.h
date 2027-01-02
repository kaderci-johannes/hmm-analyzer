#pragma once // shame on you! #pragma twice, shame on me!

#include <vector>

#include "defs/Track.h"

namespace analysis
{
	namespace core
	{
		class Muon : public Track
		{
			public:
				Muon() : Track() {this->reset();}

				virtual void reset()
				{
					_isTracker = 0;
					_isStandalone = 0;
					_isGlobal = 0;
					_isPFcand = 0;
					_isTight = 0;
					_isMedium = 0;
					_isLoose = 0;
					_nStations = 0;
					_nL = 0;

					_ptscare = 0;
					_ptfsr = 0;
					_etafsr = 0;
					_phifsr = 0;
					_massfsr = 0;
					_normChi2 = 0;
					_dz = 0;
					_dxy = 0;
					_d0BS = 0;
					_dzBS = 0;
					_d0PV = 0;
					_dzPV = 0;

					_nPLs = 0;
					_nTLs = 0;
					_nSLs = 0;
					_fsrPhotonIdx = 0;
					_idx = 0;

					_vfrTrk = 0;
					_nvMHits = 0;
					_nvPHits = 0;
					_nvTHits = 0;
					_nvSHits = 0;
					_nSegMts =0 ;
					_nMtsStations = 0;

					_trackIsoSumPt = 0;
					_trackIsoSumPtCorr = 0;
					_pfRelIso04_all = 0;
					_pfRelIso04_fsr = 0;
					_miniPFRelIso_all = 0;

					_hIso = 0;
					_eIso = 0;
					_relCombIso = 0;
					Track::reset();
					_track.reset();
					_isHLTMatched.clear();

					_segmentCompatibility = 0;
					_combinedQChi2LocalPosition = 0;
					_combinedQTrkKink = 0;

					_sumChargedHadronPtR03 = 0;
					_sumChargedParticlePtR03 = 0;
					_sumNeutralHadronEtR03 = 0;
					_sumPhotonEtR03 = 0;
					_sumPUPtR03 = 0;
					_sumChargedHadronPtR04 = 0;
					_sumChargedParticlePtR04 = 0;
					_sumNeutralHadronEtR04 = 0;
					_sumPhotonEtR04 = 0;
					_sumPUPtR04 = 0;
					_bsConstrainedPt = 0;
					_bsConstrainedChi2 = 0;
				}
				virtual ~Muon() {}

				bool _isTracker;
				Track _track;
				bool _isStandalone;
				bool _isGlobal;
				bool _isPFcand;
				bool _isTight;
				bool _isMedium;
				bool _isLoose;
				bool _nStations;
				u_char _nL;

				float _ptscare;
				float _ptfsr;
				float _etafsr;
				float _phifsr;
				float _massfsr;
				float _normChi2;
				float _dz;
				float _dxy;
				float _d0BS;
				float _dzBS;
				float _d0PV;
				float _dzPV;

				int _nPLs;
				int _nTLs;
				int _nSLs;
				int _fsrPhotonIdx;
				Short_t _idx;

				float _vfrTrk;
				int _nvMHits;
				int _nvPHits;
				int _nvTHits;
				int _nvSHits;
				int _nSegMts;
				int _nMtsStations;

				float _trackIsoSumPt;
				float _trackIsoSumPtCorr;
				float _pfRelIso04_all;
				float _pfRelIso04_fsr;
				float _miniPFRelIso_all;

				float _hIso;
				float _eIso;
				float _relCombIso;

				float _segmentCompatibility;
				float _combinedQChi2LocalPosition;
				float _combinedQTrkKink;
				std::vector<bool> _isHLTMatched;

				float _sumChargedHadronPtR03;
				float _sumChargedParticlePtR03;
				float _sumNeutralHadronEtR03;
				float _sumPhotonEtR03;
				float _sumPUPtR03;
				float _sumChargedHadronPtR04;
				float _sumChargedParticlePtR04;
				float _sumNeutralHadronEtR04;
				float _sumPhotonEtR04;
				float _sumPUPtR04;
				float _bsConstrainedPt;
				float _bsConstrainedChi2;


		};

		typedef std::vector<analysis::core::Muon> Muons;
	}
}
