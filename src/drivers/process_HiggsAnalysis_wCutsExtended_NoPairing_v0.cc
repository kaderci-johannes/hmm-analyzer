#include "Muon.h"
#include "Electron.h"
#include "TrigObj.h"
#include "Jet.h"
#include "FsrPhoton.h"
#include "Vertex.h"
#include "Event.h"
#include "MET.h"
#include "Flag.h"
#include "Constants.h"
#include "Streamer.h"
#include "MetaHiggs.h"
#include "defs/Macros.h"

//	ROOT headers
#include "TFile.h"
#include "TChain.h"
#include "TLeaf.h"
#include "TString.h"
#include "TMath.h"
#include "TH1D.h"
#include "TH2D.h"
#include "TLorentzVector.h"
#include "LumiReweightingStandAlone.h"
#include "HistogramSets.h"
#include "TSystem.h"
#include "correction.h"			// JSON reader for correction files - Not for Golden JSON.
#include "JetIdJson.h"			// Includes JetId related functions.

//#include "FWCore/FWLite/interface/FWLiteEnabler.h"

#include "boost/program_options.hpp"
#include <signal.h>
#include <Progbar.h>
#include "Corrections.h"
#include "Functions.h"
#define FILL_JETS(set) \
	set.hDiJetMass->Fill(dijetmass, weight); \
	set.hDiJetdeta->Fill(std::abs(deta), weight); \
	set.hDiMuonpt->Fill(p4dimuon.Pt(), weight); \
	set.hDiMuonMass->Fill(p4dimuon.M(), weight); \
	set.hDiMuoneta->Fill(p4dimuon.Eta(), weight); \
	set.hDiMuondphi->Fill(dphi, weight); \
	set.hMuonpt->Fill(p4m1.Pt(), weight); \
	set.hMuonpt->Fill(p4m2.Pt(), weight); \
	set.hMuoneta->Fill(p4m1.Eta(), weight); \
	set.hMuoneta->Fill(p4m2.Eta(), weight); \
	set.hMuonphi->Fill(p4m1.Phi(), weight); \
	set.hMuonphi->Fill(p4m2.Phi(), weight);

#define FILL_NOJETS(set) \
	set.hDiMuonpt->Fill(p4dimuon.Pt(), weight); \
	set.hDiMuonMass->Fill(p4dimuon.M(), weight); \
	set.hDiMuoneta->Fill(p4dimuon.Eta(), weight); \
	set.hDiMuondphi->Fill(dphi, weight); \
	set.hMuonpt->Fill(p4m1.Pt(), weight); \
	set.hMuonpt->Fill(p4m2.Pt(), weight); \
	set.hMuoneta->Fill(p4m1.Eta(), weight); \
	set.hMuoneta->Fill(p4m2.Eta(), weight); \
	set.hMuonphi->Fill(p4m1.Phi(), weight); \
	set.hMuonphi->Fill(p4m2.Phi(), weight);

/*	Declare/Define all the service globals
 */
std::string __inputfilename;
std::string __outputfilename;
std::string __efffilename;
bool __isMC;
bool __isNtuple;
bool __isCondor;
double __lumi;
double __sigma_bkg;
double __sumw;
bool __genPUMC;
Long64_t __ntest;
std::string __puMCfilename;
std::string __puDATAfilename;
std::atomic<bool> __continueRunning = true;

/*
 * Define all the Constants
 * for Muon:
 * lead - id 0
 * sublead - is 1
 */
enum MuonType {kLead=0, kSubLead=1};
double _muonMatchedPt = 26.;
double _muonMatchedEta = 2.4;
double _leadmuonPt = 26.;
double _subleadmuonPt = 20.;
double _leadmuonEta = 2.4;
double _subleadmuonEta = 2.4;
double _leadmuonIsoLoose = 0.25;
double _subleadmuonIsoLoose = 0.25;
double _leadmuonIsoTight = 0.15;
double _subleadmuonIsoTight = 0.15;
double _muondxy = 0.5;
double _muondz = 1.0;
double _muon_dR = 0.1;
double _leadJetPt = 35.;
double _subleadJetPt = 25.;
double _metPt = 40.;
double _dijetdEta_VBFTight = 3.5;
double _dijetMass_ggFTight = 400.;
double _dimuonPt_ggFTight = 50.;
double _dimuonPt_01JetsTight = 10.;

double _muon_dR2 = _muon_dR * _muon_dR;

//std::string const NTUPLEMAKER_NAME = "ntuplemaker_H2DiMuonMaker";
std::string const NTUPLEMAKER_NAME = "";

namespace po = boost::program_options;
using namespace analysis::core;
using namespace analysis::dimuon;
using namespace analysis::processing;

//TH1D *hEventWeights = NULL;
DimuonSet setNoVertexCuts("NoVertexCuts");			//
DimuonSet setNoMuonCuts("NoMuonCuts");				//
DimuonSet setNoCats("NoCats");
DimuonSet setnFsrZero("nFsrZero");
DimuonSet setnFsrNonzero("nFsrNonzero");
DimuonSet setAllJets("AllJets");
DimuonSet set2Jets("2Jets");
DimuonSet setVBFTight("VBFTight");
DimuonSet setggFTight("ggFTight");
DimuonSet setggFLoose("ggFLoose");

DimuonSet set01Jets("01Jets");
DimuonSet set01JetsTight("01JetsTight");
DimuonSet set01JetsLoose("01JetsLoose");
DimuonSet set01JetsBB("01JetsBB");
DimuonSet set01JetsBO("01JetsBO");
DimuonSet set01JetsBE("01JetsBE");
DimuonSet set01JetsOO("01JetsOO");
DimuonSet set01JetsOE("01JetsOE");
DimuonSet set01JetsEE("01JetsEE");
DimuonSet set01JetsTightBB("01JetsTightBB");
DimuonSet set01JetsTightBO("01JetsTightBO");
DimuonSet set01JetsTightBE("01JetsTightBE");
DimuonSet set01JetsTightOO("01JetsTightOO");
DimuonSet set01JetsTightOE("01JetsTightOE");
DimuonSet set01JetsTightEE("01JetsTightEE");
DimuonSet set01JetsLooseBB("01JetsLooseBB");
DimuonSet set01JetsLooseBO("01JetsLooseBO");
DimuonSet set01JetsLooseBE("01JetsLooseBE");
DimuonSet set01JetsLooseOO("01JetsLooseOO");
DimuonSet set01JetsLooseOE("01JetsLooseOE");
DimuonSet set01JetsLooseEE("01JetsLooseEE");

const double ptBins[] = {15, 30, 60, 120, 250, 500, 1000};
const double etaBins[] = {0.0, 0.5, 1.0, 1.5, 2.0, 2.5};
int nPtBins = sizeof(ptBins) / sizeof(ptBins[0]) - 1;
int nEtaBins = sizeof(etaBins) / sizeof(etaBins[0]) - 1;

TH2F *h_b_loose = NULL;
TH2F *h_c_loose = NULL;
TH2F *h_l_loose = NULL;
TH2F *h_b_medium = NULL;
TH2F *h_c_medium = NULL;
TH2F *h_l_medium = NULL;
TH2F *h_b_all = NULL;
TH2F *h_c_all = NULL;
TH2F *h_l_all = NULL;

bool isBarrel(Muon const& m)
{
	return std::abs(m._eta)<0.8;
}

bool isOverlap(Muon const& m)
{
	return std::abs(m._eta)>=0.8 && std::abs(m._eta)<1.6;
}

bool isEndcap(Muon const& m)
{
	return std::abs(m._eta)>=1.6 && std::abs(m._eta)<2.1;
}

bool passVertex(Vertices* v)
{
/*	for (Vertices::const_iterator it=v->begin(); it!=v->end() && n<20; ++it){
		if (std::abs(it->_z)<24 && it->_ndf>4) return true;
	}
*/
	if (!v || v->empty()) return false;
	return v->front()._npvsGood >= 1;
}

bool useBeamConstraintPt(const Muon& m){
	if(!std::isfinite(m._bsConstrainedChi2)) return false;
	if(m._bsConstrainedChi2 >= 30.f) return false;

	if(!std::isfinite(m._bsConstrainedPt)) return false;
	if(m._bsConstrainedPt <= 0.f) return false;

	return true;
}

float baseMuonPtForCorrections(const Muon& m){
	return useBeamConstraintPt(m) ? m._bsConstrainedPt : m._pt;
}

inline float nLayers(const Muon& m){
	return (m._nL > 0 ? (float)m._nL : 12.0f);
}

float muCorrScale(const Muon& m, const vector<std::unique_ptr<correction::CorrectionSet>>& csets, bool isMC, uint32_t evt = 0, uint32_t lumi = 0){
	const double pt0 = baseMuonPtForCorrections(m);
	if(!std::isfinite(pt0) || pt0 <= 0.0) return 1.0f;
	const int q = (m._charge > 0 ? +1 : -1);
	const double eta = m._eta;
	const double phi = m._phi;
	const float nL = nLayers(m);

	float LowPtThreshold = 0.;

	double pt_scaled = pt0;
	for(auto &cset : csets){
		pt_scaled = pt_scale(!isMC, pt_scaled, eta, phi, q, *cset, LowPtThreshold);
		if (!std::isfinite(pt_scaled) || pt_scaled <= 0.0) return 1.0f;
	}

	return static_cast<float>(pt_scaled / pt0);
}

double corrBSPt(Muon const& m, const vector<std::unique_ptr<correction::CorrectionSet>>& csets, bool isMC, uint32_t evt = 0, uint32_t lumi = 0){
	const float pt0 = baseMuonPtForCorrections(m);
	return pt0*muCorrScale(m, csets, isMC, evt, lumi);
}

bool passMuonHLT(TrigObjs* trigobjs, Muon const& m, bool isMC, uint32_t evt, uint32_t lumi){
//	if (/*(m._isHLTMatched[1] || m._isHLTMatched[0]) &&*/
//		m._pt>_muonMatchedPt && std::abs(m._eta)<_muonMatchedEta)
//		return true;
	if(!trigobjs) return false;
	if(trigobjs->size() == 0) return false;

//	double corrected_pt = corrBSPt(m, csets, isMC, evt, lumi);
//	double corrected_pt = m._ptfsr;
	if(m._ptfsr <= _muonMatchedPt) return false;

	for(auto it = trigobjs->begin(); it != trigobjs->end(); ++it){
		if(std::abs(it->_id) != 13) continue;
		if((it->_filterBits & (1 << 3)) == 0 ) continue;		// COMMENTED OUT FOR ROUND0 SYNC, PUT BACK IN FOR ROUND1.
		float deta = m._eta - it->_eta;
		float dphi = std::remainder(m._phi - it->_phi, 2.0 * M_PI);
//		if (dphi > M_PI) dphi = 2.0f * M_PI - dphi;
		float dR2 = deta * deta + dphi * dphi;
		if (dR2 < _muon_dR2) return true;	// Within loops, sqrt is computationally intensive. Therefore, the comparison is done through dR^2.
	}
	return false;
}

bool passIsoMu24Leg(TrigObjs *trigobjs, const Muon& mu, bool isMC, uint32_t evt, uint32_t lumi){
	if(!mu._isMedium)
		return false;

	if(mu._pfRelIso04_fsr >= 0.25)
		return false;

	if(-_muonMatchedEta > mu._eta || mu._eta >= _muonMatchedEta)
		return false;

	return passMuonHLT(trigobjs, mu, isMC, evt, lumi);
}

bool passMuon(Muon const& m, int year, MuonType id=kLead)
{
	float pt = m._pt;
	float ptfsr = m._ptfsr;
	float eta = m._etafsr;
	float dxy = std::abs(m._dxy);
	float dz = std::abs(m._dz);
	bool muid = (ptfsr < 30. && year > 2023) ? m._isTight : m._isMedium;
	bool dxyz = true;	// May not be necessary..
	//	dxyz = (dxy < _muondxy) && (dz < _muondz);

	if (id==kLead)
	{
		bool iso = (ptfsr < 30. && year > 2023) ? (m._pfRelIso04_fsr < _leadmuonIsoTight) : (m._pfRelIso04_fsr < _leadmuonIsoLoose);
		if (ptfsr > _leadmuonPt && -_leadmuonEta <= eta && eta < _leadmuonEta && muid && iso && dxyz) return true;
	}
	else
	{
		bool iso = (ptfsr < 30. && year > 2023) ? (m._pfRelIso04_fsr < _subleadmuonIsoTight) : (m._pfRelIso04_fsr < _subleadmuonIsoLoose);
		if (ptfsr > _subleadmuonPt && -_subleadmuonEta <= eta && eta < _subleadmuonEta && muid && iso && dxyz) return true;
	}
	return false;
}

bool passMuons(Muon const& m1, Muon const& m2, TrigObjs* trigobjs, /*const vector<std::unique_ptr<correction::CorrectionSet>>& csets, */bool isMC, uint32_t evt, uint32_t lumi, int year)
{
	float pt1_corr = m1._ptfsr; //corrBSPt(m1, csets, isMC, evt, lumi);
	float pt2_corr = m2._ptfsr; //corrBSPt(m2, csets, isMC, evt, lumi);
	bool is_m1Lead = pt1_corr>=pt2_corr;
	Muon const& leadmuon = is_m1Lead ? m1 : m2;
	Muon const& subleadmuon = is_m1Lead ? m2 : m1;
	float lead_pt_corr      = std::max(pt1_corr, pt2_corr);
	float sublead_pt_corr   = std::min(pt1_corr, pt2_corr);

	bool OS = m1._charge*m2._charge == -1;	// Opposite signed muons
	bool passLead = passMuon(leadmuon, year, kLead);
	bool passSublead = passMuon(subleadmuon, year, kSubLead);
	bool passHLT = passIsoMu24Leg(trigobjs, m1, isMC, evt, lumi) || passIsoMu24Leg(trigobjs, m2, isMC, evt, lumi);	// Disabled during ROUND0, re-enabled during ROUND1.

	return OS && passLead && passSublead && passHLT;
}

bool vetoExtraMuons(Muons* M, int year){				// exclude events with certain extra leptons - NOT VH
	if(!M || M->empty()) return true;		// This safeguard is a bit overkill, since the analysis strictly uses the SingleMuon trigger(s).
	int Nmu = 0;
	for(const auto& m : *M){
		bool gt = m._isGlobal || m._isTracker;
		bool id = m._isMedium;
		bool iso = m._miniPFRelIso_all<0.4;
		if(m._ptfsr>10 && -2.4<=m._etafsr && m._etafsr<2.4 && gt && id && iso/* && std::abs(m._dxy)<0.5 && std::abs(m._dz)<1*/) Nmu++;		// ROUND0
	}
	return Nmu != 2;
}

bool vetoElectrons(Electrons* E){			// exclude events with certain extra leptons - NOT VH
	if(!E || E->empty()) return false;		// No electron, no reason to veto.
	for(const auto& e : *E){
		bool sc = e._deltaEtaSC>1.4442 && e._deltaEtaSC<1.5660;	// Supercluster eta
		bool iso = e._miniPFRelIso_all<0.4;
		if(e._pt > 10 && std::abs(e._eta) < 2.5 && e._mvaIso_WP80 && sc && iso) return true;
	}
	return false;
}

float jetMuondR(float jeta,float jphi, float meta, float mphi){
	return std::hypot(jeta-meta, std::remainder(jphi-mphi, 2*M_PI));
}

void categorize(TrigObjs* trigobjs, std::vector<Jet> jets_selected, vector<TLorentzVector> p4jets, int nJet_selected, Jet& dijet, Muon const& mu1, Muon const& mu2, Muon& dimuon, FsrPhotons* fsrphotons, Vertex const& vertex, MET const& met, Event& event,	TFile* effroot, bool isgenjet, const correction::CorrectionSet& cset_btag, pair<int,int> Y_ERA, double& btag_sf_l, double& btag_sf_m, bool& cat_isGGH, bool& cat_isVBF, bool& mode0, bool& mode1, Short_t& jetidx1_lead, Short_t& jetidx1_sub, bool& bveto, bool& passCategorize, bool isMC=false, bool isNtuple=false, float scale=1., int im=-1, int ievent=0, float genweight=1.)
{
	// Muons
	TLorentzVector p4m1, p4m2, p4m1_fsr, p4m2_fsr;
	float weight = scale * genweight;
	int year = Y_ERA.first;
	int period = Y_ERA.second;

	p4m1.SetPtEtaPhiM(mu1._pt, mu1._eta, mu1._phi, mu1._mass);
	p4m2.SetPtEtaPhiM(mu2._pt, mu2._eta, mu2._phi, mu2._mass);
	p4m1_fsr.SetPtEtaPhiM(mu1._ptfsr, mu1._etafsr, mu1._phifsr, mu1._massfsr);
	p4m2_fsr.SetPtEtaPhiM(mu2._ptfsr, mu2._etafsr, mu2._phifsr, mu2._massfsr);

//	FsrPhoton fsr1;
//	FsrPhoton fsr2;
//	int idx1 = mu1._fsrPhotonIdx;
//	int idx2 = mu2._fsrPhotonIdx;

//	if(idx1 > -1) fsr1 = fsrphotons->at(idx1);
//	if(idx2 > -1) fsr2 = fsrphotons->at(idx2);

	TLorentzVector p4dimuon = p4m1 + p4m2;
	TLorentzVector p4dimuon_fsr = p4m1_fsr + p4m2_fsr;

//	if(p4dimuon.M()<=50. || p4dimuon.M()>=200.) return;		// Was a part of ROUND0.

	float M = p4dimuon_fsr.M();
	if(M > 120. && M < 130.) event._massRegion |= (1<<0);		// Signal region
	if((M > 110. && M < 120.) || (M > 130. && M < 150.)) event._massRegion |= (1<<1);	// Higgs sideband
	if(M > 110. && M < 150.) event._massRegion |= (1<<2);		// Signal extended
	if(M > 70. && M < 110.) event._massRegion |= (1<<3);		// Z sideband
	if(M > 76. && M < 106.) event._massRegion |= (1<<4);		// Restricted Z sideband
	if(M > 60. && M < 160.) event._massRegion |= (1<<5);		// Mass inclusive

	dimuon._pt = p4dimuon.Pt();
	dimuon._eta = p4dimuon.Eta();
	dimuon._phi = p4dimuon.Phi();
	dimuon._ptfsr = p4dimuon_fsr.Pt();
	dimuon._etafsr = p4dimuon_fsr.Eta();
	dimuon._phifsr = p4dimuon_fsr.Phi();
	if(!isMC && isNtuple && p4dimuon_fsr.M()>=120. && p4dimuon_fsr.M()<=130.){
		dimuon._mass = -99.;
		dimuon._massfsr = -99.;
	}
	else{
		dimuon._mass = p4dimuon.M();
		dimuon._massfsr = p4dimuon_fsr.M();
	}

	double p4m1_pt = p4m1.Pt();
	double p4m2_pt = p4m2.Pt();
	double p4m1_ptfsr = p4m1_fsr.Pt();
	double p4m2_ptfsr = p4m2_fsr.Pt();
	double p4m1_eta = p4m1.Eta();
	double p4m2_eta = p4m2.Eta();
	double p4m1_etafsr = p4m1_fsr.Eta();
	double p4m2_etafsr = p4m2_fsr.Eta();
	double p4m1_phi = p4m1.Phi();
	double p4m2_phi = p4m2.Phi();
	double p4fsr1_phifsr = p4m1_fsr.Phi();
	double p4fsr2_phifsr = p4m2_fsr.Phi();

	double mass_dimuon = p4dimuon.M();
	double mass_dimuon_fsr = p4dimuon_fsr.M();
	double y_dimuon = p4dimuon.Rapidity();
	double y_dimuon_fsr = p4dimuon_fsr.Rapidity();
	double p4m1_div_m_mumu = p4m1_pt/mass_dimuon;
	double p4m2_div_m_mumu = p4m2_pt/mass_dimuon;
	double p4m1_div_m_mumufsr = p4m1_ptfsr/dimuon._massfsr;
	double p4m2_div_m_mumufsr = p4m2_ptfsr/dimuon._massfsr;

	// Alexi's request - comparison between uncorrected and corrected
	double p4m1raw_pt = p4m1.Pt();
	double p4m2raw_pt = p4m2.Pt();
	double p4m1raw_eta = p4m1.Eta();
	double p4m2raw_eta = p4m2.Eta();
	double p4m1raw_phi = p4m1.Phi();
	double p4m2raw_phi = p4m2.Phi();
	double mass_dimuon_raw = p4dimuon.M();
	////

	double p4jet_pt_l = 0;
	double p4jet_eta_l = 0;
	double p4jet_phi_l = 0;
	double p4jet_pt_s = 0;
	double p4jet_eta_s = 0;
	double p4jet_phi_s = 0;
	double zepp = -1;

	if(nJet_selected>0){
		double yj1 = p4jets[0].Rapidity();
		p4jet_pt_l = p4jets[0].Pt();
		p4jet_eta_l = p4jets[0].Eta();
		p4jet_phi_l = p4jets[0].Phi();
	}
	if(nJet_selected>1){
		double yj1 = p4jets[0].Rapidity();
		double yj2 = p4jets[1].Rapidity();
		p4jet_pt_s = p4jets[1].Pt();
		p4jet_eta_s = p4jets[1].Eta();
		p4jet_phi_s = p4jets[1].Phi();
		const double deltaY = std::abs(yj1 - yj2);
		if(deltaY>1.e-6) zepp = (y_dimuon - (yj1 + yj2)/2)/deltaY;
	}

	// Collins - Sopper variables
	double dphi = p4m1.DeltaPhi(p4m2);
	bool mu1_isNegative = (mu1._charge < 0);
	TLorentzVector muMinus = mu1_isNegative ? p4m1 : p4m2;
	TLorentzVector muPlus = mu1_isNegative ? p4m2 : p4m1;

	TVector3 B = -p4dimuon.BoostVector();

	TLorentzVector muMinus_b = muMinus;
	TLorentzVector muPlus_b = muPlus;
	muMinus_b.Boost(B);
	muPlus_b.Boost(B);

	TLorentzVector beam1(0., 0. ,1., 1.);
	TLorentzVector beam2(0., 0. ,-1., 1.);
	beam1.Boost(B);
	beam2.Boost(B);

	TVector3 b1 = beam1.Vect().Unit();
	TVector3 b2 = beam2.Vect().Unit();
	TVector3 zcs = (b1 - b2).Unit();
	TVector3 xcs = (b1 + b2).Unit();
	TVector3 ycs = zcs.Cross(xcs).Unit();

	TVector3 muMinus_b_hat = muMinus_b.Vect().Unit();

	double cosThetaCS = muMinus_b_hat.Dot(zcs);
	double phiCS = std::atan2(muMinus_b_hat.Dot(ycs), muMinus_b_hat.Dot(xcs)); // [-π, π]

	if(!__isNtuple){
		//	Fill the No Categorization Set
		setNoCats.hDiMuonpt->Fill(p4dimuon.Pt(), weight);
		setNoCats.hDiMuonMass_full->Fill(mass_dimuon, weight);
		setNoCats.hDiMuonMass_Jpsi->Fill(mass_dimuon, weight);
		setNoCats.hDiMuonMass_Upsi->Fill(mass_dimuon, weight);
		setNoCats.hDiMuonMass->Fill(mass_dimuon, weight);
		setNoCats.hDiMuonMass_Higgs->Fill(mass_dimuon, weight);
		setNoCats.hDiMuonMass_Higgs2->Fill(mass_dimuon, weight);
		setNoCats.hDiMuonMass_Higgs25->Fill(mass_dimuon, weight);
		setNoCats.hDiMuonMass_Higgs3->Fill(mass_dimuon, weight);
		setNoCats.hDiMuonMass_Higgs35->Fill(mass_dimuon, weight);
		setNoCats.hDiMuonMassFSR->Fill(mass_dimuon_fsr, weight);
		setNoCats.hDiMuonMassFSR_Higgs->Fill(mass_dimuon_fsr, weight);
		setNoCats.hDiMuonMassFSR_Higgs2->Fill(mass_dimuon_fsr, weight);
		setNoCats.hDiMuonMassFSR_Higgs25->Fill(mass_dimuon_fsr, weight);
		setNoCats.hDiMuonMassFSR_Higgs3->Fill(mass_dimuon_fsr, weight);
		setNoCats.hDiMuonMassFSR_Higgs35->Fill(mass_dimuon_fsr, weight);
		setNoCats.hDiMuoneta->Fill(p4dimuon.Eta(), weight);
		setNoCats.hDiMuondphi->Fill(dphi, weight);
		setNoCats.hMuonpt_l->Fill(p4m1_pt, weight);
		setNoCats.hMuonpt_s->Fill(p4m2_pt, weight);
		setNoCats.hMuoneta->Fill(p4m1_eta, weight);
		setNoCats.hMuoneta->Fill(p4m2_eta, weight);
		setNoCats.hMuonphi->Fill(p4m1_phi, weight);
		setNoCats.hMuonphi->Fill(p4m2_phi, weight);
		setNoCats.hDiMuonpteta->Fill(p4dimuon.Eta(), p4dimuon.Pt(), weight);
		setNoCats.hMuonpteta->Fill(p4m1_eta, p4m1_pt, weight);
		setNoCats.hMuonpteta->Fill(p4m2_eta, p4m2_pt, weight);
		setNoCats.hDiMuonptM->Fill(mass_dimuon, p4dimuon.Pt(), weight);
		setNoCats.hYvsX->Fill(vertex._x,vertex._y,weight);
		setNoCats.hZ->Fill(vertex._z,weight);
		setNoCats.hMuonptpt->Fill(p4m1_pt, p4m2_pt, weight);

		if(fsrphotons->size()==0)
		{
			setnFsrZero.hDiMuonpt->Fill(p4dimuon.Pt(), weight);
			setnFsrZero.hDiMuonMass->Fill(mass_dimuon, weight);
			setnFsrZero.hDiMuonMass_full->Fill(mass_dimuon, weight);
			setnFsrZero.hDiMuonMass_Higgs->Fill(mass_dimuon, weight);
			setnFsrZero.hDiMuonMass_Higgs2->Fill(mass_dimuon, weight);
			setnFsrZero.hDiMuonMass_Higgs25->Fill(mass_dimuon, weight);
			setnFsrZero.hDiMuonMass_Higgs3->Fill(mass_dimuon, weight);
			setnFsrZero.hDiMuonMass_Higgs35->Fill(mass_dimuon, weight);
			setnFsrZero.hDiMuonMassFSR->Fill(mass_dimuon_fsr, weight);
			setnFsrZero.hDiMuonMassFSR_Higgs->Fill(mass_dimuon_fsr, weight);
			setnFsrZero.hDiMuonMassFSR_Higgs2->Fill(mass_dimuon_fsr, weight);
			setnFsrZero.hDiMuonMassFSR_Higgs25->Fill(mass_dimuon_fsr, weight);
			setnFsrZero.hDiMuonMassFSR_Higgs3->Fill(mass_dimuon_fsr, weight);
			setnFsrZero.hDiMuonMassFSR_Higgs35->Fill(mass_dimuon_fsr, weight);
			setnFsrZero.hDiMuoneta->Fill(p4dimuon.Eta(), weight);
			setnFsrZero.hDiMuondphi->Fill(dphi, weight);
			setnFsrZero.hMuonpt_l->Fill(p4m1_pt, weight);
			setnFsrZero.hMuonpt_s->Fill(p4m2_pt, weight);
			setnFsrZero.hMuoneta->Fill(p4m1_eta, weight);
			setnFsrZero.hMuoneta->Fill(p4m2_eta, weight);
			setnFsrZero.hMuonphi->Fill(p4m1_phi, weight);
			setnFsrZero.hMuonphi->Fill(p4m2_phi, weight);
			setnFsrZero.hDiMuonpteta->Fill(p4dimuon.Eta(), p4dimuon.Pt(), weight);
			setnFsrZero.hMuonpteta->Fill(p4m1_eta, p4m1_pt, weight);
			setnFsrZero.hMuonpteta->Fill(p4m2_eta, p4m2_pt, weight);
			setnFsrZero.hDiMuonptM->Fill(mass_dimuon, p4dimuon.Pt(), weight);
		}

		else
		{
			setnFsrNonzero.hDiMuonpt->Fill(p4dimuon.Pt(), weight);
			setnFsrNonzero.hDiMuonMass->Fill(mass_dimuon, weight);
			setnFsrNonzero.hDiMuonMass_full->Fill(mass_dimuon, weight);
			setnFsrNonzero.hDiMuonMass_Higgs->Fill(mass_dimuon, weight);
			setnFsrNonzero.hDiMuonMass_Higgs2->Fill(mass_dimuon, weight);
			setnFsrNonzero.hDiMuonMass_Higgs25->Fill(mass_dimuon, weight);
			setnFsrNonzero.hDiMuonMass_Higgs3->Fill(mass_dimuon, weight);
			setnFsrNonzero.hDiMuonMass_Higgs35->Fill(mass_dimuon, weight);
			setnFsrNonzero.hDiMuonMassFSR->Fill(mass_dimuon_fsr, weight);
			setnFsrNonzero.hDiMuonMassFSR_Higgs->Fill(mass_dimuon_fsr, weight);
			setnFsrNonzero.hDiMuonMassFSR_Higgs2->Fill(mass_dimuon_fsr, weight);
			setnFsrNonzero.hDiMuonMassFSR_Higgs25->Fill(mass_dimuon_fsr, weight);
			setnFsrNonzero.hDiMuonMassFSR_Higgs3->Fill(mass_dimuon_fsr, weight);
			setnFsrNonzero.hDiMuonMassFSR_Higgs35->Fill(mass_dimuon_fsr, weight);
			setnFsrNonzero.hDiMuoneta->Fill(p4dimuon.Eta(), weight);
			setnFsrNonzero.hDiMuondphi->Fill(dphi, weight);
			setnFsrNonzero.hMuonpt_l->Fill(p4m1_pt, weight);
			setnFsrNonzero.hMuonpt_s->Fill(p4m2_pt, weight);
			setnFsrNonzero.hMuoneta->Fill(p4m1_eta, weight);
			setnFsrNonzero.hMuoneta->Fill(p4m2_eta, weight);
			setnFsrNonzero.hMuonphi->Fill(p4m1_phi, weight);
			setnFsrNonzero.hMuonphi->Fill(p4m2_phi, weight);
			setnFsrNonzero.hDiMuonpteta->Fill(p4dimuon.Eta(), p4dimuon.Pt(), weight);
			setnFsrNonzero.hMuonpteta->Fill(p4m1_eta, p4m1_pt, weight);
			setnFsrNonzero.hMuonpteta->Fill(p4m2_eta, p4m2_pt, weight);
			setnFsrNonzero.hDiMuonptM->Fill(mass_dimuon, p4dimuon.Pt(), weight);
		}
	}

//	ADDITIONAL THINGS TO PUT IN...
//	Isolation Cuts
//	Track/Calorimeter Isolation
//	Impact Paraimeter Cuts
//	Transverse Impact Parameter (d_0)
//	Event Topology Cuts
//	Number of Jets
//	MET
//	Muon ID and Trigger Cuts
//	Muon Quality Cuts --> Ex. # of hits in tracker/muon system
//	Triggers --> Ex. Single-Muon Triggers
//	Background Rejection Cuts
//	Drell-Yan Processes
//	Pileup Mitigation

//	Filling efficiency maps
	double btag_m;
	double btag_l;
	if(year==2022){
		if(period==1){
			btag_l = 0.0470f;			// 2022
			btag_m = 0.2450f;			// 2022
		}
		else if(period==2){
			btag_l = 0.0499f;			// 2022EE
			btag_m = 0.2605f;			// 2022EE
		}
		else{
			throw std::runtime_error("Invalid era (B-tag WPs).");
		}
	}
	else if(year==2023){
		if(period==1){
			btag_l = 0.0358f;			// 2023
			btag_m = 0.1917f;			// 2023
		}
		else if(period==2){
			btag_l = 0.0359f;			// 2023 BPix
			btag_m = 0.1919f;			// 2023 BPix
		}
		else{
			throw std::runtime_error("Invalid era (B-tag WPs).");
		}
	}
	else if(year>2023){
		if(period==1){
			btag_l = 0.0246f;			// 2024 || 2025
			btag_m = 0.1272f;			// 2024 || 2025
		}
		else{
			throw std::runtime_error("Invalid era (B-tag WPs).");
		}
	}

	if(!effroot && __isMC && !isNtuple){
		for(auto jet : jets_selected){
			if(std::abs(jet._eta)<2.5){
				if(jet._hadronFlavour == 5){
					h_b_all->Fill(jet._ptcorr, std::abs(jet._eta), weight);
					if(jet._btag>btag_m) h_b_medium->Fill(jet._ptcorr, std::abs(jet._eta), weight);
					if(jet._btag>btag_l) h_b_loose->Fill(jet._ptcorr, std::abs(jet._eta), weight);
				}
				if(jet._hadronFlavour == 4){
					h_c_all->Fill(jet._ptcorr, std::abs(jet._eta), weight);
					if(jet._btag>btag_m) h_c_medium->Fill(jet._ptcorr, std::abs(jet._eta), weight);
					if(jet._btag>btag_l) h_c_loose->Fill(jet._ptcorr, std::abs(jet._eta), weight);
				}
				if(jet._hadronFlavour == 0){
					h_l_all->Fill(jet._ptcorr, std::abs(jet._eta), weight);
					if(jet._btag>btag_m) h_l_medium->Fill(jet._ptcorr, std::abs(jet._eta), weight);
					if(jet._btag>btag_l) h_l_loose->Fill(jet._ptcorr, std::abs(jet._eta), weight);
				}
			}
		}
		return;
	}

//	JET B-TAG CUTS - NOT TTH
	int nb_loose=0;
	for(auto jet : jets_selected){
		if(std::abs(jet._eta)<2.5){
			if(jet._btag>btag_m){			// Medium b-tag cut
				if(__isNtuple){	// Disabled during ROUND0, re-enabled during ROUND1.
					bveto=true;
				}
				else{
					return;
				}
			}
			if(jet._btag>btag_l) nb_loose++;	// Loose b-tag cut
			if(nb_loose>1){
				if(__isNtuple){
					bveto=true;
				}
				else{
					return;
				}
			}
		}
	}

	if(isNtuple && __isMC){
		for(auto jet : jets_selected){
			if(std::abs(jet._eta) >= 2.5) continue;
			btag_sf_l *= BTAG("L", jet._hadronFlavour, jet._ptcorr, jet._eta, cset_btag, year)[0];	// [0]: Nominal, [1] and [2] are up and down, respectively.
			btag_sf_m *= BTAG("M", jet._hadronFlavour, jet._ptcorr, jet._eta, cset_btag, year)[0];	// [0]: Nominal, [1] and [2] are up and down, respectively.
		}
	}

	if(effroot && __isMC && !__isNtuple){
		// Initialize corrections here, if necessary
//		for(auto flav : {0, 4, 5, 3}) for(int i=-1;i<2;i++) for(auto wp : {"L", "M"}) for(auto pt : {30., 98.}) cout<<flav<<" "<<i<<" "<<wp<<" "<<pt<<" "<<BTAG(wp, flav, pt, eta, cset_btag)[i+1]<<endl;
		auto efficiencies = EffFinder(effroot);
		double P0_MC=1., P0_Data=1.;
		double P1_MC=0., P1_Data=0.;
		for(auto jet : jets_selected){
			if(std::abs(jet._eta)<2.5){
				double eff_l, eff_m, sf_l, sf_m, p0_mc, p0_data, p1_mc, p1_data;
				if(jet._hadronFlavour==5){
					int bin_l = efficiencies[0]->FindBin(jet._ptcorr, std::abs(jet._eta));
					int bin_m = efficiencies[1]->FindBin(jet._ptcorr, std::abs(jet._eta));
					eff_l = efficiencies[0]->GetBinContent(bin_l);
					eff_m = efficiencies[1]->GetBinContent(bin_m);
					sf_l = BTAG("L", 5, jet._ptcorr, jet._eta, cset_btag, year)[0];	// [0]: Nominal, [1] and [2] are up and down, respectively.
					sf_m = BTAG("M", 5, jet._ptcorr, jet._eta, cset_btag, year)[0];	// [0]: Nominal, [1] and [2] are up and down, respectively.
				}
				else if(jet._hadronFlavour==4){
					int bin_l = efficiencies[2]->FindBin(jet._ptcorr, std::abs(jet._eta));
					int bin_m = efficiencies[3]->FindBin(jet._ptcorr, std::abs(jet._eta));
					eff_l = efficiencies[2]->GetBinContent(bin_l);
					eff_m = efficiencies[3]->GetBinContent(bin_m);
					sf_l = BTAG("L", 4, jet._ptcorr, jet._eta, cset_btag, year)[0];	// [0]: Nominal, [1] and [2] are up and down, respectively.
					sf_m = BTAG("M", 4, jet._ptcorr, jet._eta, cset_btag, year)[0];	// [0]: Nominal, [1] and [2] are up and down, respectively.
				}
				else if(jet._hadronFlavour==0){
					int bin_l = efficiencies[4]->FindBin(jet._ptcorr, std::abs(jet._eta));
					int bin_m = efficiencies[5]->FindBin(jet._ptcorr, std::abs(jet._eta));
					eff_l = efficiencies[4]->GetBinContent(bin_l);
					eff_m = efficiencies[5]->GetBinContent(bin_m);
					sf_l = BTAG("L", 0, jet._ptcorr, jet._eta, cset_btag, year)[0];	// [0]: Nominal, [1] and [2] are up and down, respectively.
					sf_m = BTAG("M", 0, jet._ptcorr, jet._eta, cset_btag, year)[0];	// [0]: Nominal, [1] and [2] are up and down, respectively.
				}
				else{
					return;
				}
				eff_l = std::clamp(eff_l, 0., 1.);
				eff_m = std::clamp(eff_m, 0., eff_l);
				p0_mc = 1 - eff_l;					// 0 tagged, MC
				p0_data = 1 - sf_l*eff_l;			// 0 tagged, Data
				p1_mc = eff_l - eff_m;				// 1 tagged, MC
				p1_data = eff_l*sf_l - eff_m*sf_m;	// 1 tagged, Data

				P1_MC = P0_MC*p1_mc + P1_MC*p0_mc;
				P1_Data = P0_Data*p1_data + P1_Data*p0_data;
				P0_MC *= p0_mc;
				P0_Data *= p0_data;
			}
		}
		double w_btag = (P0_Data + P1_Data)/(P0_MC + P1_MC);
		if(std::isfinite(w_btag)) weight *= w_btag;
	}

	if(p4jets.size()<2)
	{
		cat_isGGH=true;
		if(!__isNtuple){
			for(auto hSet : {set01Jets, setAllJets}){
				hSet.hDiMuonpt->Fill(p4dimuon_fsr.Pt(), weight);
				hSet.hDiMuonMass->Fill(mass_dimuon_fsr, weight);
				hSet.hDiMuonMass_full->Fill(mass_dimuon_fsr, weight);
				hSet.hDiMuonMass_Higgs->Fill(mass_dimuon_fsr, weight);
				hSet.hDiMuoneta->Fill(p4dimuon_fsr.Eta(), weight);
				hSet.hDiMuondphi->Fill(dphi, weight);
				hSet.hMuonpt_l->Fill(p4m1_pt, weight);
				hSet.hMuonpt_s->Fill(p4m2_pt, weight);
				hSet.hMuoneta->Fill(p4m1_eta, weight);
				hSet.hMuoneta->Fill(p4m2_eta, weight);
				hSet.hMuonphi->Fill(p4m1_phi, weight);
				hSet.hMuonphi->Fill(p4m2_phi, weight);
				hSet.hMuonptpt->Fill(p4m1_pt, p4m2_pt, weight);
			}
		}
	}

	if (p4jets.size()>=2)
	{
		TLorentzVector p4lead = p4jets[0];
		TLorentzVector p4sub = p4jets[1];
//		for(auto p4jet : p4jets){
//			if(p4jet.Pt() > p4lead.Pt()){
//				p4sub = p4lead;
//				p4lead = p4jet;
//			}
//			else if(p4jet.Pt() > p4sub.Pt()){
//				p4sub = p4jet;
//			}
//		}

		TLorentzVector dijet4 = p4lead + p4sub;
		float dijetpt = dijet4.Pt();
		float detajj = std::abs(p4lead.Eta() - p4sub.Eta());
		float dphijj = std::abs(p4lead.DeltaPhi(p4sub));
		float dijetmass = dijet4.M();
		float dijeteta = dijet4.Eta();
		double deta_mm_jj = std::abs(p4dimuon.Eta() - dijet4.Eta());
		double dphi_mm_jj = std::abs(p4dimuon.DeltaPhi(dijet4));
		dijet._pt = dijetpt;
		dijet._eta = dijeteta;
		dijet._deta = detajj;
		dijet._mass = dijetmass;
		if((p4lead.Pt()<=35. || p4sub.Pt()<=25. || dijetmass<=400. || detajj<=2.5)){
			cat_isGGH=true;
			if(!__isNtuple){
				for(auto hSet : {set2Jets, setAllJets}){
					hSet.hDiJetMass->Fill(dijetmass, weight);
					hSet.hDiJeteta->Fill(dijeteta, weight);
					hSet.hDiJetdeta->Fill(detajj, weight);
					hSet.hDiJetPt->Fill(dijetpt, weight);
					hSet.hDiMuonpt->Fill(p4dimuon_fsr.Pt(), weight);
					hSet.hDiMuonMass->Fill(mass_dimuon_fsr, weight);
					hSet.hDiMuonMass_full->Fill(mass_dimuon_fsr, weight);
					//Alexi's request
					hSet.hDiMuonMass_full_raw->Fill(mass_dimuon_raw, weight);
					////
					hSet.hDiMuonMass_Higgs->Fill(mass_dimuon_fsr, weight);
					hSet.hDiMuoneta->Fill(p4dimuon_fsr.Eta(), weight);
					hSet.hDiMuondphi->Fill(dphi, weight);
					hSet.hMuonpt_l->Fill(p4m1_pt, weight);
					hSet.hMuonpt_s->Fill(p4m2_pt, weight);
					hSet.hMuoneta->Fill(p4m1_eta, weight);
					hSet.hMuoneta->Fill(p4m2_eta, weight);
					hSet.hMuonphi->Fill(p4m1_phi, weight);
					hSet.hMuonphi->Fill(p4m2_phi, weight);
					hSet.hMuonptpt->Fill(p4m1_pt, p4m2_pt, weight);
				}
			}
		}
		else{
			cat_isVBF=true;
			mode0=true;
		}
		if(isNtuple){
			float best = -1.;
			float ptl_max, pts_max, deta_max;
			for(int i=0; i<jets_selected.size(); i++){
				for(int j=i+1; j<jets_selected.size(); j++){
					float ptlead = jets_selected[i]._ptcorr;
					float etalead = jets_selected[i]._eta;
					float philead = jets_selected[i]._phi;
					float masslead = jets_selected[i]._mass;
					float ptsub = jets_selected[j]._ptcorr;
					float etasub = jets_selected[j]._eta;
					float phisub = jets_selected[j]._phi;
					float masssub = jets_selected[j]._mass;
					TLorentzVector p4lead, p4sub;
					p4lead.SetPtEtaPhiM(ptlead, etalead, philead, masslead);
					p4sub.SetPtEtaPhiM(ptsub, etasub, phisub, masssub);
					TLorentzVector p4 = p4lead + p4sub;
					if(best < p4.M()){
						best = p4.M();
						ptl_max = ptlead;
						pts_max = ptsub;
						deta_max = std::abs(etalead-etasub);
						jetidx1_lead = jets_selected[i]._idx;
						jetidx1_sub = jets_selected[j]._idx;
					}
				}
			}
			if(ptl_max > 35. && pts_max > 25  && best > 400. && deta_max > 2.5) mode1=true;
		}
		//else cout<<"nJ>=2 Fail pTlead, Mjj, |deta|:"<<p4lead.Pt()<<", "<<dijetmass<<", "<<detajj<<endl;
	}
	passCategorize=true;
	return;
}

float sampleinfo(std::string const& inputname)
{
	Streamer s(inputname, NTUPLEMAKER_NAME+"/Meta");
	s.chainup();

	using namespace analysis::dimuon;
	MetaHiggs *meta=NULL;
	s._chain->SetBranchAddress("Meta", &meta);

	long long int numEvents = 0;
	long long int numEventsWeighted = 0;
	for (int i=0; i<s._chain->GetEntries(); i++)
	{
		s._chain->GetEntry(i);
		numEvents+=meta->_nEventsProcessed;
		numEventsWeighted+=meta->_sumEventWeights;
	}
	std::cout 
		<< "#events processed total = " << numEvents << std::endl
		<< "#events weighted total = " << numEventsWeighted << std::endl;

	return numEventsWeighted;
}

void generatePUMC()
{
	std::cout << "### Generate PU MC file...." << std::endl;
	TFile *pufile = new TFile(__puMCfilename.c_str(), "recreate");
	//TH1D *h = new TH1D("pileup", "pileup", 50, 0, 50);
	TH1D *h = new TH1D("pileup", "pileup", 99, 0, 99);

	Streamer s(__inputfilename, NTUPLEMAKER_NAME+"/Events");
	s.chainup();

	EventAuxiliary *aux=NULL;
	s._chain->SetBranchAddress("EventAuxiliary", &aux);
	int numEvents = s._chain->GetEntries();
	for (uint32_t i=0; i<numEvents; i++)
	{
		s._chain->GetEntry(i);
		h->Fill(aux->_nPU, aux->_genWeight);
	}

	pufile->Write();
	pufile->Close();
}

void process()
{
	TFile *outroot = nullptr;
	TFile *effroot=nullptr;
	TFile *fNtuple = nullptr;
	TTree *ntuple = nullptr;
	Float_t Norm = __lumi*__sigma_bkg/__sumw;
	if(!__isNtuple){
		if(__efffilename!="") effroot = TFile::Open(__efffilename.c_str(), "r");
		outroot = new TFile(__outputfilename.c_str(), "recreate");
		outroot->cd();
		setNoVertexCuts.init();
		setNoMuonCuts.init();
		setNoCats.init();
		setnFsrZero.init();
		setnFsrNonzero.init();
		setAllJets.init();
		set2Jets.init();
		set01Jets.init();
		setVBFTight.init();
		setggFTight.init();
		setggFLoose.init();
		set01JetsTight.init();
		set01JetsLoose.init();
		set01JetsBB.init();
		set01JetsBO.init();
		set01JetsBE.init();
		set01JetsOO.init();
		set01JetsOE.init();
		set01JetsEE.init();
		set01JetsTightBB.init();
		set01JetsTightBO.init();
		set01JetsTightBE.init();
		set01JetsTightOO.init();
		set01JetsTightOE.init();
		set01JetsTightEE.init();
		set01JetsLooseBB.init();
		set01JetsLooseBO.init();
		set01JetsLooseBE.init();
		set01JetsLooseOO.init();
		set01JetsLooseOE.init();
		set01JetsLooseEE.init();

		gDirectory->mkdir("Efficiencies");
		gDirectory->cd("Efficiencies");
		h_b_loose = new TH2F("h_b_loose", "h_b_loose", nPtBins, ptBins, nEtaBins, etaBins);		// Loose
		h_c_loose = new TH2F("h_c_loose", "h_c_loose", nPtBins, ptBins, nEtaBins, etaBins);		// Loose
		h_l_loose = new TH2F("h_l_loose", "h_l_loose", nPtBins, ptBins, nEtaBins, etaBins);		// Loose
		h_b_medium = new TH2F("h_b_medium", "h_b_medium", nPtBins, ptBins, nEtaBins, etaBins);	// Medium
		h_c_medium = new TH2F("h_c_medium", "h_c_medium", nPtBins, ptBins, nEtaBins, etaBins);	// Medium
		h_l_medium = new TH2F("h_l_medium", "h_l_medium", nPtBins, ptBins, nEtaBins, etaBins);	// Medium
		h_b_all = new TH2F("h_b_all", "h_b_all", nPtBins, ptBins, nEtaBins, etaBins);				// All
		h_c_all = new TH2F("h_c_all", "h_c_all", nPtBins, ptBins, nEtaBins, etaBins);				// All
		h_l_all = new TH2F("h_l_all", "h_l_all", nPtBins, ptBins, nEtaBins, etaBins);				// All
		h_b_loose->Sumw2();
		h_c_loose->Sumw2();
		h_l_loose->Sumw2();
		h_b_medium->Sumw2();
		h_c_medium->Sumw2();
		h_l_medium->Sumw2();
		h_b_all->Sumw2();
		h_c_all->Sumw2();
		h_l_all->Sumw2();
		gDirectory->cd("../");
	}

//	hEventWeights = new TH1D("eventWeights", "eventWeights", 100, -1., 1.);

	//	get the total events, etc...

	#if 0
	long long int numEventsWeighted = sampleinfo(__inputfilename);
	#endif

	/// TODO understand what this is
	/// how was filled
	/// how used downstream
//	auto numEventsWeighted = 100;
//	hEventWeights->Fill(0.5, numEventsWeighted);

	//	generate the MC Pileup histogram
	if (__genPUMC && __isMC)
		generatePUMC();

	Streamer streamer(__inputfilename, "Events");
	streamer.chainup();
	pair<int,int> Y = year_period(__inputfilename);
	int year = Y.first;
	int period = Y.second;

	Electrons *electrons=NULL;
	Muons *muons=NULL;
	Muons *goodmuons=NULL;
	Muons muons1;
	Muons muons2;
	TrigObjs *trigobjs=NULL;
	Jets *jets=NULL;
	GenJets *genjets=NULL;
	FsrPhotons *fsrphotons=NULL;
	Vertices *vertices=NULL;
//	Event *event_=NULL;
	EventAuxiliary *aux=NULL;
	MET *met=NULL;

	#define ROOT_CHAIN streamer._chain

	bool intt_e=false, intt_m=false, intt_j=false, intt_gj=false, intt_f=false, intt_p=false, intt_t=false, intt_npvs=false, intt_npvsGood=false;
	Int_t nElectron_s, nMuon_s, nJet_s, nGenJet_s=0, nFsrPhoton_s, nTrigObj_s, PV_npvs_s, PV_npvsGood_s;
	UInt_t nElectron_u, nMuon_u, nJet_u, nGenJet_u=0, nFsrPhoton_u, nTrigObj_u;
	UChar_t PV_npvs_u, PV_npvsGood_u;

	if(strcmp(streamer._chain->GetLeaf("nElectron")->GetTypeName(),"Int_t")==0){
		streamer._chain->SetBranchAddress("nElectron", &nElectron_s);
		intt_e=true;
	}
	else{
		streamer._chain->SetBranchAddress("nElectron", &nElectron_u);
	}

	if(strcmp(streamer._chain->GetLeaf("nMuon")->GetTypeName(),"Int_t")==0){
		streamer._chain->SetBranchAddress("nMuon", &nMuon_s);
		intt_m=true;
	}
	else{
		streamer._chain->SetBranchAddress("nMuon", &nMuon_u);
	}

	if(strcmp(streamer._chain->GetLeaf("nJet")->GetTypeName(),"Int_t")==0){
		streamer._chain->SetBranchAddress("nJet", &nJet_s);
		intt_j=true;
	}
	else{
		streamer._chain->SetBranchAddress("nJet", &nJet_u);
	}

	if(strcmp(streamer._chain->GetLeaf("nFsrPhoton")->GetTypeName(),"Int_t")==0){
		streamer._chain->SetBranchAddress("nFsrPhoton", &nFsrPhoton_s);
		intt_f=true;
	}
	else{
		streamer._chain->SetBranchAddress("nFsrPhoton", &nFsrPhoton_u);
	}

	if(strcmp(streamer._chain->GetLeaf("nTrigObj")->GetTypeName(),"Int_t")==0){
		streamer._chain->SetBranchAddress("nTrigObj", &nTrigObj_s);
		intt_t=true;
	}
	else{
		streamer._chain->SetBranchAddress("nTrigObj", &nTrigObj_u);
	}

	if(strcmp(streamer._chain->GetLeaf("PV_npvs")->GetTypeName(),"Int_t")==0){
		streamer._chain->SetBranchAddress("PV_npvs", &PV_npvs_s);
		intt_npvs=true;
	}
	else{
		streamer._chain->SetBranchAddress("PV_npvs", &PV_npvs_u);
	}

	if(strcmp(streamer._chain->GetLeaf("PV_npvsGood")->GetTypeName(),"Int_t")==0){
		streamer._chain->SetBranchAddress("PV_npvsGood", &PV_npvsGood_s);
		intt_npvsGood=true;
	}
	else{
		streamer._chain->SetBranchAddress("PV_npvsGood", &PV_npvsGood_u);
	}

	if(streamer._chain->GetBranch("nGenJet")){
		if(strcmp(streamer._chain->GetLeaf("nGenJet")->GetTypeName(),"Int_t")==0){
			streamer._chain->SetBranchAddress("nGenJet", &nGenJet_s);
			intt_gj=true;
		}
		else{
			streamer._chain->SetBranchAddress("nGenJet", &nGenJet_u);
		}
	}

	bool isGenJet = true;
	UChar_t Jet_jetId[100];
	Short_t Jet_genJetIdx[100];
	Int_t nGenJet = 0;
	Float_t genWeight=1., Pileup_nTrueInt=1.;
	Float_t GenJet_pt[100], GenJet_eta[100], GenJet_phi[100], GenJet_mass[100], Jet_btagUParTAK4B[100], Jet_btagPNetB[100];
	UChar_t Jet_hadronFlavour[100];

	if(streamer._chain->GetBranch("Jet_btagPNetB")){
		streamer._chain->SetBranchAddress("Jet_btagPNetB", &Jet_btagPNetB);
	}

	if(streamer._chain->GetBranch("Jet_btagUParTAK4B")){
		streamer._chain->SetBranchAddress("Jet_btagUParTAK4B", &Jet_btagUParTAK4B);
	}

//	if(streamer._chain->GetBranch("Jet_jetId")){
//		streamer._chain->SetBranchAddress("Jet_jetId", &Jet_jetId);
//	}

	if(__isMC){
		streamer._chain->SetBranchAddress("genWeight", &genWeight);
		streamer._chain->SetBranchAddress("Pileup_nTrueInt", &Pileup_nTrueInt);

		streamer._chain->SetBranchAddress("Jet_hadronFlavour", &Jet_hadronFlavour);
		if(streamer._chain->GetBranch("Jet_genJetIdx")){
			streamer._chain->SetBranchAddress("Jet_genJetIdx", &Jet_genJetIdx);
		}
		else{
			for(Short_t& j : Jet_genJetIdx) j=-2;
			isGenJet = false;
		}

		streamer._chain->SetBranchAddress("GenJet_pt", &GenJet_pt);
		streamer._chain->SetBranchAddress("GenJet_eta", &GenJet_eta);
		streamer._chain->SetBranchAddress("GenJet_phi", &GenJet_phi);
		streamer._chain->SetBranchAddress("GenJet_mass", &GenJet_mass);
	}
//	Jet_btagDeepFlavB
//	Jet_btagPNetB

	SET_BRANCH_ULONG64(event);
	SET_BRANCH_UINT(luminosityBlock);
	SET_BRANCH_UINT(run);

	SET_BRANCH_FLOAT(PV_ndof);
	SET_BRANCH_FLOAT(PV_x);
	SET_BRANCH_FLOAT(PV_y);
	SET_BRANCH_FLOAT(PV_z);

	SET_BRANCH_BOOL(Flag_goodVertices);
	SET_BRANCH_BOOL(Flag_globalSuperTightHalo2016Filter);
	SET_BRANCH_BOOL(Flag_EcalDeadCellTriggerPrimitiveFilter);
	SET_BRANCH_BOOL(Flag_BadPFMuonFilter);
	SET_BRANCH_BOOL(Flag_BadPFMuonDzFilter);
	SET_BRANCH_BOOL(Flag_hfNoisyHitsFilter);
	SET_BRANCH_BOOL(Flag_eeBadScFilter);
	SET_BRANCH_BOOL(Flag_ecalBadCalibFilter);

	SET_BRANCH_FLOAT_ARRAY(TrigObj_pt);
	SET_BRANCH_FLOAT_ARRAY(TrigObj_eta);
	SET_BRANCH_FLOAT_ARRAY(TrigObj_phi);
	SET_BRANCH_USHORT_ARRAY(TrigObj_id);
	SET_BRANCH_INT_ARRAY(TrigObj_filterBits);

	SET_BRANCH_FLOAT_ARRAY(Electron_pt);
	SET_BRANCH_FLOAT_ARRAY(Electron_eta);
	//SET_BRANCH_FLOAT_ARRAY(Electron_phi);
	SET_BRANCH_FLOAT_ARRAY(Electron_deltaEtaSC);
	SET_BRANCH_BOOL_ARRAY(Electron_mvaIso_WP80);
	SET_BRANCH_FLOAT_ARRAY(Electron_miniPFRelIso_all);
	//SET_BRANCH_UCHAR_ARRAY(Electron_cutBased);

	SET_BRANCH_INT_ARRAY(Muon_nStations);
	SET_BRANCH_FLOAT_ARRAY(Muon_pt);
	SET_BRANCH_FLOAT_ARRAY(Muon_bsConstrainedPt);
	SET_BRANCH_FLOAT_ARRAY(Muon_bsConstrainedChi2);
	SET_BRANCH_FLOAT_ARRAY(Muon_eta);
	SET_BRANCH_FLOAT_ARRAY(Muon_phi);
	SET_BRANCH_FLOAT_ARRAY(Muon_mass);
	SET_BRANCH_FLOAT_ARRAY(Muon_dz);
	SET_BRANCH_FLOAT_ARRAY(Muon_dxy);
	SET_BRANCH_INT_ARRAY(Muon_charge);
	SET_BRANCH_UCHAR_ARRAY(Muon_nTrackerLayers);
	SET_BRANCH_BOOL_ARRAY(Muon_isGlobal);
	SET_BRANCH_BOOL_ARRAY(Muon_isPFcand);
	SET_BRANCH_BOOL_ARRAY(Muon_isTracker);
	SET_BRANCH_BOOL_ARRAY(Muon_isStandalone);
	SET_BRANCH_BOOL_ARRAY(Muon_mediumId);
	SET_BRANCH_BOOL_ARRAY(Muon_tightId);
	SET_BRANCH_SHORT_ARRAY(Muon_fsrPhotonIdx);
	SET_BRANCH_FLOAT_ARRAY(Muon_pfRelIso04_all);
	SET_BRANCH_FLOAT_ARRAY(Muon_miniPFRelIso_all);
	SET_BRANCH_BOOL(HLT_IsoMu24);

//	SET_BRANCH_UCHAR_ARRAY(Muon_miniIsoId);

//	MET_* branches
//	Float_t MET_pt=0.f;
//	Float_t MET_phi=0.f;
//	if(streamer._chain->GetBranch("PuppiMET_pt")){
//		streamer._chain->SetBranchAddress("PuppiMET_pt", &MET_pt);
//	}
//	else{
//		streamer._chain->SetBranchAddress("MET_pt", &MET_pt);
//	}
//	if(streamer._chain->GetBranch("PuppiMET_phi")){
//		streamer._chain->SetBranchAddress("PuppiMET_phi", &MET_phi);
//	}
//	else{
//		streamer._chain->SetBranchAddress("MET_phi", &MET_phi);
//	}
//	SET_BRANCH_FLOAT(MET_pt);
//	SET_BRANCH_FLOAT(MET_phi);
	SET_BRANCH_FLOAT(PuppiMET_pt);
	SET_BRANCH_FLOAT(PuppiMET_phi);

	SET_BRANCH_FLOAT_ARRAY(Jet_eta);
	SET_BRANCH_FLOAT_ARRAY(Jet_mass);
	SET_BRANCH_FLOAT_ARRAY(Jet_pt);
	SET_BRANCH_FLOAT_ARRAY(Jet_phi);
	SET_BRANCH_FLOAT_ARRAY(Jet_area);
	SET_BRANCH_FLOAT_ARRAY(Jet_rawFactor);
	SET_BRANCH_FLOAT_ARRAY(Jet_chHEF);
	SET_BRANCH_FLOAT_ARRAY(Jet_neHEF);
	SET_BRANCH_FLOAT_ARRAY(Jet_chEmEF);
	SET_BRANCH_FLOAT_ARRAY(Jet_neEmEF);
	SET_BRANCH_FLOAT_ARRAY(Jet_muEF);
	SET_BRANCH_UCHAR_ARRAY(Jet_chMultiplicity);
	SET_BRANCH_UCHAR_ARRAY(Jet_neMultiplicity);
	SET_BRANCH_FLOAT(Rho_fixedGridRhoFastjetAll);
//	SET_BRANCH_FLOAT_ARRAY(Jet_btagDeepFlavB);
//	SET_BRANCH_FLOAT_ARRAY(Jet_btagPNetB);
//	SET_BRANCH_FLOAT_ARRAY(Jet_btagUParTAK4B);

	SET_BRANCH_FLOAT_ARRAY(FsrPhoton_pt);
	SET_BRANCH_FLOAT_ARRAY(FsrPhoton_phi);
	SET_BRANCH_FLOAT_ARRAY(FsrPhoton_eta);
	SET_BRANCH_FLOAT_ARRAY(FsrPhoton_relIso03);
	SET_BRANCH_FLOAT_ARRAY(FsrPhoton_dROverEt2);
	SET_BRANCH_SHORT_ARRAY(FsrPhoton_muonIdx);
	SET_BRANCH_SHORT_ARRAY(FsrPhoton_electronIdx);

	trigobjs = new std::vector<TrigObj>();
	electrons = new std::vector<Electron>();
	muons = new std::vector<Muon>();
	goodmuons = new std::vector<Muon>();
	jets = new std::vector<Jet>();
	genjets = new std::vector<GenJet>();
	fsrphotons = new std::vector<FsrPhoton>();
	vertices = new std::vector<Vertex>();
	met = new MET();

#if 0
	streamer._chain->SetBranchAddress("Muons", &muons);
	streamer._chain->SetBranchAddress("Jets", &jets);
	streamer._chain->SetBranchAddress("FsrPhotons", &fsrphotons);
	streamer._chain->SetBranchAddress("Photons", &photons);
	streamer._chain->SetBranchAddress("Vertices", &vertices);
	streamer._chain->SetBranchAddress("Event", &event_);
	streamer._chain->SetBranchAddress("EventAuxiliary", &aux);
	streamer._chain->SetBranchAddress("MET", &met);
#endif

	//	init the PU reweighter
	reweight::LumiReWeighting *weighter = NULL;
/*	if (__isMC)	// CAUSES SEGFAULT
	{
		std::cout << "mcPU=" << __puMCfilename << "  dataPU="
			<< __puDATAfilename << std::endl;
		TString mc_pileupfile = __puMCfilename.c_str();
		TString data_pileupfile = __puDATAfilename.c_str();
		weighter = new reweight::LumiReWeighting(
		mc_pileupfile.Data(), data_pileupfile.Data(), "pileup", "pileup");
	}
*/
	std::string epoch = to_string(year) + "_" + to_string(period) + "_";
	auto cset_BSC = correction::CorrectionSet::from_file(epoch + "schemaV2_BSC.json");				// Mixed
	auto cset_Regular = correction::CorrectionSet::from_file(epoch + "schemaV2_Regular.json");		// Mixed
	auto cset_muonZ = correction::CorrectionSet::from_file(epoch + "muon_Z.json.gz");				// Mixed
	auto cset_jerc = correction::CorrectionSet::from_file(epoch + "jet_jerc.json.gz");				// MC and Data
	//auto cset_jer = correction::CorrectionSet::from_file(epoch + "jer_smear.json.gz");			// MC only
	auto cset_jetveto = correction::CorrectionSet::from_file(epoch + "jetvetomaps.json.gz");		// MC and Data
	auto cset_jetid = correction::CorrectionSet::from_file(epoch + "jetid.json.gz");				// MC and Data
	auto cset_btag = correction::CorrectionSet::from_file(epoch + "btagging.json.gz");				// MC only
	std::string cset_pu_filename;
//	if(year==2024 && __isNtuple){
//		cset_pu_filename = epoch + "puWeights_H.json.gz";
//	}
//	else{
//		cset_pu_filename = epoch + "puWeights.json.gz";
//	}
	cset_pu_filename = epoch + "puWeights.json.gz";
	auto cset_puweight = correction::CorrectionSet::from_file(cset_pu_filename);					// MC only

	Json json_golden;
	std::vector<std::string> json_files;
	if(!__isMC){
		if(year==2022){
			if(period==1){
				json_files.push_back("2022_1_B_355100_355769_Golden.json");
				json_files.push_back("2022_1_C_355862_357482_Golden.json");
				json_files.push_back("2022_1_D_357538_357900_Golden.json");
			}
			else if(period==2){
				json_files.push_back("2022_2_E_359022_360331_Golden.json");
				json_files.push_back("2022_2_F_360390_362167_Golden.json");
				json_files.push_back("2022_2_G_362433_362760_Golden.json");
			}
		}
		else if(year==2023){
			if(period==1){
				json_files.push_back("2023_1_C_367095_368823_Golden.json");
			}
			else if(period==2){
				json_files.push_back("2023_2_D_369803_370790_Golden.json");
			}
		}
		else if(year==2024){
			json_files.push_back("2024_1_H_Golden.json");
			if(!__isNtuple){
				json_files.push_back("2024_1_C_Golden.json");
				json_files.push_back("2024_1_D_Golden.json");
				json_files.push_back("2024_1_E_Golden.json");
				json_files.push_back("2024_1_F_Golden.json");
				json_files.push_back("2024_1_G_Golden.json");
				json_files.push_back("2024_1_I_Golden.json");
			}
		}

		for (const auto& fName : json_files){
			std::ifstream file(fName);

			if (!file.is_open()){
				throw std::runtime_error("Golden Json file(s) could not open.." + fName);
			}

			Json temp;
			file >> temp;
			json_golden.update(temp);
		}
	}

	Int_t nElectron, nMuon, nJet, nJet_selected, nFsrPhoton, nPhoton, nTrigObj, PV_npvs, PV_npvsGood;
	std::string sample_ID;
	if(__isNtuple) sample_ID = sample_id(__inputfilename);
	std::string trig_dec = "HLT_IsoMu24";
	bool cat_isGGH;
	bool cat_isVBF;
	bool match1;
	bool match2;
	bool electronveto;
	bool extramuonveto;
	bool bveto;
	bool passCategorize;
	bool mode0, mode1;
	bool jetidtight_lead, jetidtight_sub, jetidtightLV_lead, jetidtightLV_sub;
	bool signal, HSideband, signalExt, ZSideband, ZSidebandRest, massInc;

	Short_t muonidx_lead, muonidx_sub, jetidx0_lead, jetidx0_sub, jetidx1_lead, jetidx1_sub;
	Float_t Muon_pt_scare[100], Muon_pt_fsr[100], Muon_eta_fsr[100], Muon_phi_fsr[100], Muon_mass_fsr[100];
	Float_t Dimuon_mass=0., Dimuon_pt=0., Dimuon_massfsr=0., Dimuon_ptfsr=0.;
	Float_t mupt_lead=0., mupt_sub=0., mueta_lead=0., mueta_sub=0., jetpt_lead=0., jetpt_sub=0., jeteta_lead=0., jeteta_sub=0.;

	Float_t Jet_pt_corr[100], Jet_eta_corr[100], Jet_phi_corr[100];
	Float_t Dijet_pt=0., Dijet_eta=0., Dijet_mass=0., Dijet_deta=0.;

	Float_t genWeightNorm;
	double sf_muid1, sf_muiso1, sf_muid2, sf_muiso2, sf_mutrig, sf_btag_l, sf_btag_m, sf, pu;

	std::string MET_coll = "PuppiMET";
	if(__isNtuple){
		fNtuple = new TFile(("ntuple_"+__outputfilename).c_str(),"recreate");
		ntuple = new TTree;
		ntuple->SetAutoFlush(-30000000LL);	// Root file/TTree overflow protection - Approximately 30 MB
		ntuple->SetAutoSave(-100000000LL);	// Root file/TTree overflow protection - Approximately 100 MB
		ntuple->SetName("ntuple");
		ntuple->Branch("event", &event, "event/l");
		ntuple->Branch("luminosityBlock", &luminosityBlock, "luminosityBlock/i");
		ntuple->Branch("run", &run, "run/i");
		ntuple->Branch("sample_id", &sample_ID);
		ntuple->Branch("trigger_decision", &trig_dec);
		ntuple->Branch("cat_isGGH", &cat_isGGH);
		ntuple->Branch("cat_isVBF", &cat_isVBF);
		ntuple->Branch("mode0", &mode0);
		ntuple->Branch("mode1", &mode1);
		ntuple->Branch("e_veto", &electronveto);
		ntuple->Branch("b_veto", &bveto);
		ntuple->Branch("signal", &signal);
		ntuple->Branch("HSideband", &HSideband);
		ntuple->Branch("signalExt", &signalExt);
		ntuple->Branch("ZSideband", &ZSideband);
		ntuple->Branch("ZSidebandRest", &ZSidebandRest);
		ntuple->Branch("massInc", &massInc);

		ntuple->Branch("nMuon", &nMuon, "nMuon/I");
		ntuple->Branch("Muon_pt", Muon_pt, "Muon_pt[nMuon]/F");
		ntuple->Branch("Muon_eta", Muon_eta, "Muon_eta[nMuon]/F");
		ntuple->Branch("Muon_phi", Muon_phi, "Muon_phi[nMuon]/F");
		ntuple->Branch("Muon_mass", Muon_mass, "Muon_mass[nMuon]/F");
		ntuple->Branch("Muon_pt_scare", Muon_pt_scare, "Muon_pt_scare[nMuon]/F");
		ntuple->Branch("Muon_pt_fsr", Muon_pt_fsr, "Muon_pt_fsr[nMuon]/F");
		ntuple->Branch("Muon_eta_fsr", Muon_eta_fsr, "Muon_eta_fsr[nMuon]/F");
		ntuple->Branch("Muon_phi_fsr", Muon_phi_fsr, "Muon_phi_fsr[nMuon]/F");
		ntuple->Branch("Muon_mass_fsr", Muon_mass_fsr, "Muon_mass_fsr[nMuon]/F");
		ntuple->Branch("Muon_ptlead", &mupt_lead, "Muon_ptlead/F");
		ntuple->Branch("Muon_ptsub", &mupt_sub, "Muon_ptsub/F");
		ntuple->Branch("Muon_etalead", &mueta_lead, "Muon_etalead/F");
		ntuple->Branch("Muon_etasub", &mueta_sub, "Muon_etasub/F");
		ntuple->Branch("Muon_idxlead", &muonidx_lead);
		ntuple->Branch("Muon_idxsub", &muonidx_sub);
		ntuple->Branch("Muon_charge", Muon_charge, "Muon_charge[nMuon]/I");
		ntuple->Branch("Muon_pfRelIso04_all", Muon_pfRelIso04_all, "Muon_pfRelIso04_all[nMuon]/F");
		ntuple->Branch("Muon_mediumId", Muon_mediumId, "Muon_mediumId[nMuon]/O");
		ntuple->Branch("Muon_tightId", Muon_tightId, "Muon_tightId[nMuon]/O");
		ntuple->Branch("HLT_IsoMu24", &HLT_IsoMu24, "HLT_IsoMu24/O");
		ntuple->Branch("TriggerMatch1", &match1, "TriggerMatch1/O");
		ntuple->Branch("TriggerMatch2", &match2, "TriggerMatch2/O");

		ntuple->Branch("Dimuon_mass", &Dimuon_mass, "Dimuon_mass/F");
		ntuple->Branch("Dimuon_pt", &Dimuon_pt, "Dimuon_pt/F");
		ntuple->Branch("Dimuon_massfsr", &Dimuon_massfsr, "Dimuon_massfsr/F");
		ntuple->Branch("Dimuon_ptfsr", &Dimuon_ptfsr, "Dimuon_ptfsr/F");

		ntuple->Branch("nJet", &nJet, "nJet/I");
		ntuple->Branch("nJet_selected", &nJet_selected, "nJet_selected/I");
		ntuple->Branch("Jet_pt", Jet_pt, "Jet_pt[nJet]/F");
		ntuple->Branch("Jet_eta", Jet_eta, "Jet_eta[nJet]/F");
		ntuple->Branch("Jet_phi", Jet_phi, "Jet_phi[nJet]/F");
		ntuple->Branch("Jet_pt_corr", Jet_pt_corr, "Jet_pt_corr[nJet]/F");
		ntuple->Branch("Jet_eta_corr", Jet_eta_corr, "Jet_eta_corr[nJet]/F");
		ntuple->Branch("Jet_phi_corr", Jet_phi_corr, "Jet_phi_corr[nJet]/F");
		ntuple->Branch("Jet_ptlead", &jetpt_lead, "Jet_ptlead/F");
		ntuple->Branch("Jet_ptsub", &jetpt_sub, "Jet_ptsub/F");
		ntuple->Branch("Jet_etalead", &jeteta_lead, "Jet_etalead/F");
		ntuple->Branch("Jet_etasub", &jeteta_sub, "Jet_etasub/F");
		ntuple->Branch("Jet_idx0lead", &jetidx0_lead);
		ntuple->Branch("Jet_idx0sub", &jetidx0_sub);
		ntuple->Branch("Jet_idx1lead", &jetidx1_lead);
		ntuple->Branch("Jet_idx1sub", &jetidx1_sub);
		ntuple->Branch("Jetid_tight_lead", &jetidtight_lead, "Jetid_tight_lead/O");
		ntuple->Branch("Jetid_tight_sub", &jetidtight_sub, "Jetid_tight_sub/O");
		ntuple->Branch("Jetid_tightLV_lead", &jetidtightLV_lead, "Jetid_tightLV_lead/O");
		ntuple->Branch("Jetid_tightLV_sub", &jetidtightLV_sub, "Jetid_tightLV_sub/O");
		ntuple->Branch("Jet_btagUParTAK4B", Jet_btagUParTAK4B, "Jet_btagUParTAK4B[nJet]/F");

		ntuple->Branch("Dijet_pt", &Dijet_pt, "Dijet_pt/F");
		ntuple->Branch("Dijet_eta", &Dijet_eta, "Dijet_eta/F");
		ntuple->Branch("Dijet_mass", &Dijet_mass, "Dijet_mass/F");
		ntuple->Branch("Dijet_deta", &Dijet_deta, "Dijet_deta/F");

		ntuple->Branch("PuppiMET_pt", &PuppiMET_pt, "PuppiMET_pt/F");
		ntuple->Branch("PuppiMET_phi", &PuppiMET_phi, "PuppiMET_phi/F");
		ntuple->Branch("MET_collection", &MET_coll);

		if(__isMC){
			cout<<"Creating MC specific branches..";
			ntuple->Branch("genWeight", &genWeight, "genWeight/F");
			ntuple->Branch("genWeightNorm", &genWeightNorm, "genWeightNorm/F");
			ntuple->Branch("w_pu", &pu, "w_pu/D");
			cout<<"Done!"<<endl<<endl;
		}
		ntuple->Branch("w_muid1",&sf_muid1);
		ntuple->Branch("w_muiso1",&sf_muiso1);
		ntuple->Branch("w_muid2",&sf_muid2);
		ntuple->Branch("w_muiso2",&sf_muiso2);
		ntuple->Branch("w_mutrig",&sf_mutrig);
		ntuple->Branch("sf_btag_l", &sf_btag_l, "sf_btag_l/D");
		ntuple->Branch("sf_btag_m", &sf_btag_m, "sf_btag_m/D");

		ntuple->Branch("Flag_goodVertices", &Flag_goodVertices);
		ntuple->Branch("Flag_globalSuperTightHalo2016Filter", &Flag_globalSuperTightHalo2016Filter);
		ntuple->Branch("Flag_EcalDeadCellTriggerPrimitiveFilter", &Flag_EcalDeadCellTriggerPrimitiveFilter);
		ntuple->Branch("Flag_BadPFMuonFilter", &Flag_BadPFMuonFilter);
		ntuple->Branch("Flag_BadPFMuonDzFilter", &Flag_BadPFMuonDzFilter);
		ntuple->Branch("Flag_hfNoisyHitsFilter", &Flag_hfNoisyHitsFilter);
		ntuple->Branch("Flag_eeBadScFilter", &Flag_eeBadScFilter);
		ntuple->Branch("Flag_ecalBadCalibFilter", &Flag_ecalBadCalibFilter);
	}
	float rho = 0.;

	//	Event loop
	Long64_t numEntries = streamer._chain->GetEntries();
	if(numEntries < 0){
		throw std::runtime_error("Input file entry number error. Entries = " + numEntries);
	}
	for (Long64_t i=0; i<numEntries && __continueRunning; i++)
	{
		mode0=false; mode1=false; match1=false; match2=false; passCategorize=false; jetidtight_lead=false; jetidtight_sub=false; jetidtightLV_lead=false; jetidtightLV_sub=false;
		jetidx0_lead = -1, jetidx0_sub = -1, jetidx1_lead = -1, jetidx1_sub = -1;
		sf_muid1=1.; sf_muiso1=1.; sf_muid2=1.; sf_muiso2=1.; sf_mutrig=1.; sf_btag_l=1.; sf_btag_m=1.; sf=1.; pu=1.;
		if(i==__ntest) break;		// Limit number of events for testing purposes - Type: Long64_t, Max. value: std::numeric_limits<Long64_t>::max()
		trigobjs->clear();
		electrons->clear();
		muons->clear();
		goodmuons->clear();
		jets->clear();
		genjets->clear();
		fsrphotons->clear();
		vertices->clear();
		muons1.clear(); muons2.clear();
		streamer._chain->GetEntry(i);

		rho = Rho_fixedGridRhoFastjetAll;
		int_assign(intt_e, nElectron, nElectron_s, nElectron_u);
		int_assign(intt_m, nMuon, nMuon_s, nMuon_u);
		int_assign(intt_j, nJet, nJet_s, nJet_u);
		int_assign(intt_f, nFsrPhoton, nFsrPhoton_s, nFsrPhoton_u);
		int_assign(intt_t, nTrigObj, nTrigObj_s, nTrigObj_u);
		int_assign(intt_npvs, PV_npvs, PV_npvs_s, PV_npvs_u);
		int_assign(intt_npvsGood, PV_npvsGood, PV_npvsGood_s, PV_npvsGood_u);
		int_assign(intt_gj, nGenJet, nGenJet_s, nGenJet_u, __isMC);

		genWeightNorm = genWeight*Norm;

//		HOW TO RUN THROUGH THE ENTIRE GOLDEN JSON FILE?
//		for(auto json : {json_b,json_c}) for(auto run : json.items()) for(auto lumi : run.value()) cout<<run.key()<<" "<<lumi[0]<<" - "<<lumi[1]<<endl;

		for (size_t i=0; i<nFsrPhoton; i++){
			FsrPhoton fsrphoton;
			fsrphoton._pt = FsrPhoton_pt[i];
			fsrphoton._eta = FsrPhoton_eta[i];
			fsrphoton._phi = FsrPhoton_phi[i];
			fsrphoton._muonIdx = FsrPhoton_muonIdx[i];
			fsrphoton._electronIdx = FsrPhoton_electronIdx[i];
			fsrphoton._relIso03 = FsrPhoton_relIso03[i];
			fsrphoton._dROverEt2 = FsrPhoton_dROverEt2[i];
			fsrphotons->push_back(std::move(fsrphoton));
		}

		for (size_t i=0; i<nElectron; i++) {
			Electron electron;
			electron._pt = Electron_pt[i];
			electron._eta = Electron_eta[i];
//			electron._phi = Electron_phi[i];
			electron._deltaEtaSC = Electron_deltaEtaSC[i];
			electron._mvaIso_WP80 = Electron_mvaIso_WP80[i];
			electron._miniPFRelIso_all = Electron_miniPFRelIso_all[i];
//			electron._cutBased = Electron_cutBased[i];
			electrons->push_back(std::move(electron));
		}

		for (size_t i=0; i<nMuon; i++) {
			if(Muon_pt[i] <= 10.) continue;
			Muon mu;
			TLorentzVector mu4, fsr4;
			mu._pt = Muon_pt[i];
			mu._eta = Muon_eta[i];
			mu._phi = Muon_phi[i];
			mu._mass = Muon_mass[i];
			mu._dz = Muon_dz[i];
			mu._dxy = Muon_dxy[i];
			mu._charge = Muon_charge[i];
			mu._nL = Muon_nTrackerLayers[i];
			mu._isGlobal = Muon_isGlobal[i];
			mu._isPFcand = Muon_isPFcand[i];
			mu._isTracker = Muon_isTracker[i];
			mu._isStandalone = Muon_isStandalone[i];
			mu._isMedium = Muon_mediumId[i];
			mu._isTight = Muon_tightId[i];
			mu._nStations = Muon_nStations[i];
			mu._fsrPhotonIdx = Muon_fsrPhotonIdx[i];
			mu._idx = i;
			mu._pfRelIso04_all = Muon_pfRelIso04_all[i];
			mu._pfRelIso04_fsr = mu._pfRelIso04_all*mu._pt;
			mu._miniPFRelIso_all = Muon_miniPFRelIso_all[i];
			mu._bsConstrainedPt = Muon_bsConstrainedPt[i];
			mu._bsConstrainedChi2 = Muon_bsConstrainedChi2[i];

			// KIT Corrections
			bool isBSconstr =
			std::isfinite(mu._bsConstrainedChi2) &&
			mu._bsConstrainedChi2 < 30.f &&
			std::isfinite(mu._bsConstrainedPt) &&
			mu._bsConstrainedPt > 0.f;

			if(isBSconstr){
				if(true/*!__isNtuple*/){	// BSC disabled during ROUND0, re-enabled during ROUND1.
					mu._ptscare=pt_scale(!__isMC, mu._bsConstrainedPt, mu._eta, mu._phi, mu._charge, *cset_BSC, 26.);
					if(__isMC) mu._ptscare=pt_resol(mu._ptscare, mu._eta, mu._phi, mu._nL, event, luminosityBlock, *cset_BSC, 26.);
				}
				else{
					mu._ptscare=pt_scale(!__isMC, mu._pt, mu._eta, mu._phi, mu._charge, *cset_Regular, 26.);
					if(__isMC) mu._ptscare=pt_resol(mu._ptscare, mu._eta, mu._phi, mu._nL, event, luminosityBlock, *cset_Regular, 26.);
				}
			}
			else{
				mu._ptscare=pt_scale(!__isMC, mu._pt, mu._eta, mu._phi, mu._charge, *cset_Regular, 26.);
				if(__isMC) mu._ptscare=pt_resol(mu._ptscare, mu._eta, mu._phi, mu._nL, event, luminosityBlock, *cset_Regular, 26.);
			}

			double bestD = 0.; int best = -1;
			try{
				mu4.SetPtEtaPhiM(mu._ptscare, mu._eta, mu._phi, mu._mass);
				TLorentzVector mufsr4 = mu4;
				for(size_t g=0; g<fsrphotons->size(); ++g){
					const auto& f = fsrphotons->at(g);
					if(f._muonIdx != i) continue;
					if(f._electronIdx != -1 || f._pt<=2 || std::abs(f._eta)>=2.4 || f._pt/mu._pt > 0.4 || f._relIso03/mu._pt > 1.8 || f._dROverEt2>=.012) continue;
					fsr4.SetPtEtaPhiM(f._pt, f._eta, f._phi, 0.);
					if(mu4.DeltaR(fsr4)>=.5 || mu4.DeltaR(fsr4)<=.0001) continue;
					if(f._dROverEt2<bestD || best==-1){
						bestD = f._dROverEt2;
						best = g;
					}
				}
				if(best!=-1){
					const auto& f = fsrphotons->at(best);
					fsr4.SetPtEtaPhiM(f._pt, f._eta, f._phi, 0.);
					mufsr4 += fsr4;
					if(mu4.DeltaR(fsr4)<0.4) mu._pfRelIso04_fsr -= f._pt;
				}
				mu._ptfsr = mufsr4.Pt();
				mu._etafsr = mufsr4.Eta();
				mu._phifsr = mufsr4.Phi();
				mu._massfsr = mufsr4.M();
				mu._pfRelIso04_fsr = (mu._ptfsr>0.) ? mu._pfRelIso04_fsr/mu._ptfsr : 999.;
			}
			catch(...){
				cout<<"LAST VALUE:\nFSR Photon idx: "<<mu._fsrPhotonIdx<<endl;
				throw std::runtime_error("FSR index error.");
			}

			if(__isNtuple){
				Muon_pt_scare[i] = mu._ptscare;
				Muon_pt_fsr[i] = mu._ptfsr;
				Muon_eta_fsr[i] = mu._etafsr;
				Muon_phi_fsr[i] = mu._phifsr;
				Muon_mass_fsr[i] = mu._massfsr;
			}
		muons->push_back(std::move(mu));
		}

		// Sort muons by corrected pT (highest first)
		std::sort(
			muons->begin(),
				  muons->end(),
				  [](const Muon& a, const Muon& b) {
					  return a._ptfsr > b._ptfsr;
				  }
		);

		for(const auto& mu : *muons){
			if(mu._ptfsr<30.){
				bool id_iso = (mu._isTight) && (mu._pfRelIso04_fsr<0.15);
				if(!id_iso) continue;
			}
			else{
				bool id_iso = (mu._isMedium) && (mu._pfRelIso04_fsr<0.25);
				if(!id_iso) continue;
			}
			goodmuons->push_back(std::move(mu));
		}

		if(goodmuons->size()<2) continue;

		Muon dimuon;	// Pull the dimuon parameters (mass, pt, etc.) out of categorize ().

		for (size_t i=0; i<nTrigObj; i++) {
			TrigObj trigobj;
			trigobj._pt = TrigObj_pt[i];
			trigobj._eta = TrigObj_eta[i];
			trigobj._phi = TrigObj_phi[i];
			trigobj._id = TrigObj_id[i];
			trigobj._filterBits = TrigObj_filterBits[i];
			trigobjs->push_back(std::move(trigobj));
		}

		if(__isMC){
			for (size_t i=0; i<nGenJet; i++) {
				GenJet genjet;
				genjet._pt = GenJet_pt[i];
				genjet._eta = GenJet_eta[i];
				genjet._phi = GenJet_phi[i];
				genjet._mass = GenJet_mass[i];
				genjets->push_back(std::move(genjet));
			}
		}

		for (size_t i=0; i<nJet; i++) {
			Jet jet;
			pair<double, double> jer;

			Jet_pt_corr[i] = -999.;
			Jet_eta_corr[i] = -999.;
			Jet_phi_corr[i] = -999.;

			jet._pt = Jet_pt[i];
			jet._ptcorr = jet._pt;
			jet._eta = Jet_eta[i];
			jet._phi = Jet_phi[i];
			jet._mass = Jet_mass[i];
			jet._area = Jet_area[i];
//			jet._btagDeepFlavB = Jet_btagDeepFlavB[i];
			if(__isMC){
				jet._genJetIdx = Jet_genJetIdx[i];
				jet._hadronFlavour = Jet_hadronFlavour[i];
			}
			else{
				jet._genJetIdx = -1;
				jet._hadronFlavour = -1;
			}
			jet._rawFactor = Jet_rawFactor[i];
			jet._chHEF = Jet_chHEF[i];
			jet._neHEF = Jet_neHEF[i];
			jet._chEmEF = Jet_chEmEF[i];
			jet._neEmEF = Jet_neEmEF[i];
			jet._muEF = Jet_muEF[i];
			jet._chMult = Jet_chMultiplicity[i];
			jet._neMult = Jet_neMultiplicity[i];
			jet._idx = i;

			if(year<2024){
				jet._btag = Jet_btagPNetB[i];
			}
			else{
				jet._btag = Jet_btagUParTAK4B[i];
			}

			std::string jecNameFast, jecNameRel, jecNameAbs, jecNameRes, jerScaleName, jerResName, key_jetveto;
			if(year==2022){
				if(period==1){
					jecNameFast = __isMC ? "Summer22_22Sep2023_V4_MC_L1FastJet_AK4PFPuppi" : "Summer22_22Sep2023_V4_DATA_L1FastJet_AK4PFPuppi";
					jecNameRel = __isMC ? "Summer22_22Sep2023_V4_MC_L2Relative_AK4PFPuppi" : "Summer22_22Sep2023_V4_DATA_L2Relative_AK4PFPuppi";
					jecNameAbs = __isMC ? "Summer22_22Sep2023_V4_MC_L3Absolute_AK4PFPuppi" : "Summer22_22Sep2023_V4_DATA_L3Absolute_AK4PFPuppi";
					jecNameRes = "Summer22_22Sep2023_V4_DATA_L2L3Residual_AK4PFPuppi";
					jerScaleName = "Summer22_22Sep2023_JRV2_MC_ScaleFactor_AK4PFPuppi";
					jerResName = "Summer22_22Sep2023_JRV2_MC_PtResolution_AK4PFPuppi";
					key_jetveto = "Summer22_23Sep2023_RunCD_V1";
				}
				else if(period==2){
					jecNameFast = __isMC ? "Summer22EE_22Sep2023_V4_MC_L1FastJet_AK4PFPuppi" : "Summer22EE_22Sep2023_V4_DATA_L1FastJet_AK4PFPuppi";
					jecNameRel = __isMC ? "Summer22EE_22Sep2023_V4_MC_L2Relative_AK4PFPuppi" : "Summer22EE_22Sep2023_V4_DATA_L2Relative_AK4PFPuppi";
					jecNameAbs = __isMC ? "Summer22EE_22Sep2023_V4_MC_L3Absolute_AK4PFPuppi" : "Summer22EE_22Sep2023_V4_DATA_L3Absolute_AK4PFPuppi";
					jecNameRes = "Summer22EE_22Sep2023_V4_DATA_L2L3Residual_AK4PFPuppi";
					jerScaleName = "Summer22EE_22Sep2023_JRV2_MC_ScaleFactor_AK4PFPuppi";
					jerResName = "Summer22EE_22Sep2023_JRV2_MC_PtResolution_AK4PFPuppi";
					key_jetveto = "Summer22EE_23Sep2023_RunEFG_V1";
				}
			}
			else if(year==2023){
				if(period==1){
					jecNameFast = __isMC ? "Summer23Prompt23_V4_MC_L1FastJet_AK4PFPuppi" : "Summer23Prompt23_V4_DATA_L1FastJet_AK4PFPuppi";
					jecNameRel = __isMC ? "Summer23Prompt23_V4_MC_L2Relative_AK4PFPuppi" : "Summer23Prompt23_V4_DATA_L2Relative_AK4PFPuppi";
					jecNameAbs = __isMC ? "Summer23Prompt23_V4_MC_L3Absolute_AK4PFPuppi" : "Summer23Prompt23_V4_DATA_L3Absolute_AK4PFPuppi";
					jecNameRes = "Summer23Prompt23_V4_DATA_L2L3Residual_AK4PFPuppi";
					jerScaleName = "Summer23Prompt23_RunCv1234_JRV2_MC_ScaleFactor_AK4PFPuppi";
					jerResName = "Summer23Prompt23_RunCv1234_JRV2_MC_PtResolution_AK4PFPuppi";
					key_jetveto = "Summer23Prompt23_RunC_V1";
				}
				else if(period==2){
					jecNameFast = __isMC ? "Summer23BPixPrompt23_V4_MC_L1FastJet_AK4PFPuppi" : "Summer23BPixPrompt23_V4_DATA_L1FastJet_AK4PFPuppi";
					jecNameRel = __isMC ? "Summer23BPixPrompt23_V4_MC_L2Relative_AK4PFPuppi" : "Summer23BPixPrompt23_V4_DATA_L2Relative_AK4PFPuppi";
					jecNameAbs = __isMC ? "Summer23BPixPrompt23_V4_MC_L3Absolute_AK4PFPuppi" : "Summer23BPixPrompt23_V4_DATA_L3Absolute_AK4PFPuppi";
					jecNameRes = "Summer23BPixPrompt23_V4_DATA_L2L3Residual_AK4PFPuppi";
					jerScaleName = "Summer23BPixPrompt23_RunD_JRV2_MC_ScaleFactor_AK4PFPuppi";
					jerResName =   "Summer23BPixPrompt23_RunD_JRV2_MC_PtResolution_AK4PFPuppi";
					key_jetveto = "Summer23BPixPrompt23_RunD_V1";
				}
			}
			else if(year==2024){
				jecNameFast = __isMC ? "Summer24Prompt24_V5_MC_L1FastJet_AK4PFPuppi" : "Summer24Prompt24_V5_DATA_L1FastJet_AK4PFPuppi";
				jecNameRel = __isMC ? "Summer24Prompt24_V5_MC_L2Relative_AK4PFPuppi" : "Summer24Prompt24_V5_DATA_L2Relative_AK4PFPuppi";
				jecNameAbs = __isMC ? "Summer24Prompt24_V5_MC_L3Absolute_AK4PFPuppi" : "Summer24Prompt24_V5_DATA_L3Absolute_AK4PFPuppi";
				jecNameRes = "Summer24Prompt24_V5_DATA_L2L3Residual_AK4PFPuppi";
				jerScaleName = "Summer24Prompt24_JRV2_MC_ScaleFactor_AK4PFPuppi";
				jerResName = "Summer24Prompt24_JRV2_MC_PtResolution_AK4PFPuppi";
				key_jetveto = "Summer24Prompt24_RunBCDEFGHI_V1";
			}

			double rawscale = (1 - jet._rawFactor);
			jet._mass *= rawscale;
			jet._ptcorr *= rawscale;
			double jecfast, jecrel, jecabs, jecres, jecfactor;
			try{
				jecfast = JEC(jet._area, jet._eta, jet._ptcorr, rho, *cset_jerc, jecNameFast);
				jet._ptcorr *= jecfast;
				jecrel = (year>2023 || (year==2023 && period==2)) ? JEC(jet._eta, jet._phi, jet._ptcorr, *cset_jerc, jecNameRel) : jecrel = JEC(jet._eta, jet._ptcorr, *cset_jerc, jecNameRel);
				jet._ptcorr *= jecrel;
				jecabs = JEC(jet._eta, jet._ptcorr, *cset_jerc, jecNameAbs);
				jet._ptcorr *= jecabs;
				double pt_res = (year==2024 && jet._ptcorr<30 && std::abs(jet._eta)>2.0 && std::abs(jet._eta)<2.5) ? 30. : jet._ptcorr;
				jecres = __isMC ? 1. : JEC(run, jet._eta, pt_res, *cset_jerc, jecNameRes);
				jet._ptcorr *= jecres;
			}
			catch(const std::exception& e){
				std::cerr
				<< "JEC error for jet " << i
				<< ", year=" << year
				<< ", period=" << period
				<< ", pt=" << jet._ptcorr
				<< ", eta=" << jet._eta
				<< ": " << e.what()
				<< std::endl;
				throw;
			}
			jecfactor = jecfast*jecrel*jecabs*jecres;
			jet._mass *= jecfactor;
			if(__isMC){
				try{
					jer = JER(jet._eta, jet._ptcorr, rho, *cset_jerc, jerScaleName, jerResName);
				}
				catch(...){
					cout<<"LAST VALUES:"<<endl;
					cout<<"Jet pt: "<<jet._ptcorr<<", Jet eta: "<<jet._eta<<", Jet rho: "<<rho<<endl;
					throw std::runtime_error("JER error.");
				}
				double scale = jer.first;
				double resol = jer.second;
				bool hybridMatch = false;

				double pt_beforejer = jet._ptcorr;
				if(jet._genJetIdx>=0 && static_cast<std::size_t>(jet._genJetIdx) < genjets->size()){
					const auto& gen = genjets->at(jet._genJetIdx);
					const double dphi = std::remainder(jet._phi - gen._phi, 2.0*M_PI);
					const double deta = jet._eta - gen._eta;
					const double dR = std::hypot(deta, dphi);
					const double dPt = std::abs(jet._ptcorr - gen._pt);

					hybridMatch = dR < 0.2 && dPt < 3.0 * resol * jet._ptcorr;

					if(hybridMatch){
						const double smearFactor = std::max(0.0, 1.0 + (scale - 1) * (pt_beforejer - gen._pt) / pt_beforejer);
						jet._ptcorr = pt_beforejer * smearFactor;
					}
				}
				if(!hybridMatch && (year!=2024 || std::abs(jet._eta)>3.0 || std::abs(jet._eta)<2.5)){
					double r = deterministicGaussian(event, luminosityBlock, run, i);
					jet._ptcorr *= std::max(0.0, (1. + r*resol*TMath::Sqrt(std::max(scale*scale-1., 0.))));
				}
				jet._mass *= jet._ptcorr/pt_beforejer;
			}
			Jet_pt_corr[i] = jet._ptcorr;
			Jet_eta_corr[i] = jet._eta;
			Jet_phi_corr[i] = jet._phi;

			if(jet._ptcorr < 15.0) continue;

			try{
				jet._jetId = getJetId(jet._eta, jet._chHEF, jet._neHEF, jet._chEmEF, jet._neEmEF, jet._muEF, jet._chMult, jet._neMult, *cset_jetid);
			}
			catch(const std::exception& e){
				std::cerr
				<< "JetId error for jet " << i
				<< ", year=" << year
				<< ", period=" << period
				<< ", eta=" << jet._eta
				<< " chMult=" << static_cast<int>(Jet_chMultiplicity[i])
				<< " neMult=" << static_cast<int>(Jet_neMultiplicity[i])
				<< " total=" << jet._chMult + jet._neMult
				<< ": " << e.what()
				<< std::endl;
				throw;
			}

			const bool idTightLV = (jet._jetId & 1<<2) != 0;
			const bool passEMFraction = (jet._chEmEF + jet._neEmEF) < 0.9;
			const bool eligibleForVeto = idTightLV && passEMFraction;

			if(eligibleForVeto && !PASS_JET_VETO(jet._eta, jet._phi, *cset_jetveto, key_jetveto)) jet._passVetoMap = false;

			jets->push_back(std::move(jet));
		}

		Jet dijet;	// Pull the dijet parameters (mass, pt, etc.) out of categorize ().

		Vertex vtx;
		vtx._ndf = PV_ndof;
		vtx._x = PV_x;
		vtx._y = PV_y;
		vtx._z = PV_z;
		vtx._npvs = PV_npvs;
		vtx._npvsGood = PV_npvsGood;
		vertices->push_back(std::move(vtx));

		Flag flg;
		flg._goodVertices = Flag_goodVertices;
		flg._globalSuperTightHalo2016Filter = Flag_globalSuperTightHalo2016Filter;
		flg._EcalDeadCellTriggerPrimitiveFilter = Flag_EcalDeadCellTriggerPrimitiveFilter;
		flg._BadPFMuonFilter = Flag_BadPFMuonFilter;
		flg._BadPFMuonDzFilter = Flag_BadPFMuonDzFilter;
		flg._hfNoisyHitsFilter = Flag_hfNoisyHitsFilter;
		flg._eeBadScFilter = Flag_eeBadScFilter;
		flg._ecalBadCalibFilter = Flag_ecalBadCalibFilter;

		Event event_;
		event_._run = run;
		event_._lumi = luminosityBlock;
		event_._event = event;

		met->_pt = PuppiMET_pt;
		met->_phi = PuppiMET_phi;

		std::string puName;
		if(__isMC){
			if(year==2022){
				if(period==1){
					puName = "Collisions2022_355100_357900_eraBCD_GoldenJson";
				}
				else if(period==2){
					puName = "Collisions2022_359022_362760_eraEFG_GoldenJson";
				}
			}
			else if(year==2023){
				if(period==1){
					puName = "Collisions2023_366403_369802_eraBC_GoldenJson";
				}
				else if(period==2){
					puName = "Collisions2023_369803_370790_eraD_GoldenJson";
				}
			}
			else if(year==2024){
				std::string e;
//				if(__isNtuple){
//					e="H";
//				}
//				else{
//					e = "CDEFGHI";
//				}
				e = "CDEFGHI";
				puName = "Collisions24_" + e + "_goldenJSON";
			}
		}

		try{
			if(__isMC) pu *= PU(Pileup_nTrueInt, *cset_puweight, puName);
		}
		catch(...){
			cout<<"LAST VALUES:"<<endl;
			cout<<"Pileup_nTrueInt: "<<Pileup_nTrueInt<<endl;
			throw std::runtime_error("PU cset error");
		}

//		Old progress display
//		if (i%1000==0) std::cout << "### Event " << i << " / " << numEntries << std::endl;

		if(i==0) Progbar(0, numEntries, __inputfilename);
		if(__isCondor){
			if(((i+1)*8)%numEntries<8) Progbar(i, numEntries, __inputfilename);
		}
		else{
		if((i+1)%1000==0) Progbar(i, numEntries, __inputfilename);
		}
		if(i+1==numEntries) Progbar(numEntries-1, numEntries, __inputfilename);

		cat_isGGH = false;
		cat_isVBF = false;
		bveto = false;

//		Selections
//

		//		Golden JSON
		if(!__isMC){
			const bool goldenPass = passGoldenJSON(json_golden, run, luminosityBlock);
			if (!goldenPass) continue;
		}

		if(true /*!__isNtuple*/){	// Disabled during ROUND0, re-enabled during ROUND1.
			if(!HLT_IsoMu24) continue;

			if(!flg._goodVertices) continue;
			if(!flg._globalSuperTightHalo2016Filter) continue;
			if(!flg._EcalDeadCellTriggerPrimitiveFilter) continue;
			if(!flg._BadPFMuonFilter) continue;
			if(!flg._BadPFMuonDzFilter) continue;
			if(!flg._hfNoisyHitsFilter) continue;
			if(!flg._eeBadScFilter) continue;
			if(year>2023 && !flg._ecalBadCalibFilter) continue;
		}

		int nFlag = 0;
		if(year<2024){
			if(run>362433 && run<367144){
				for(auto& jet : *jets){
					if(!jet._passVetoMap) continue;
					if(PuppiMET_pt<100) continue;
					if(jet._pt<50) continue;
					if(-0.5 > jet._eta || jet._eta > -0.1) continue;
					if(-2.1 > jet._phi || jet._phi > -1.8) continue;
					if(jet._neEmEF < 0.9 && jet._chEmEF < 0.9) continue;
					if(std::abs(std::remainder(PuppiMET_phi-jet._phi, 2.0*M_PI)) < 2.9) continue;
					nFlag++;
				}
			}
		}
		if(nFlag>0) continue;

//		setNoVertexCuts.hFsrPhotonpt->Fill(pt);
//		setNoVertexCuts.hFsrPhotoneta->Fill(eta);
//		setNoVertexCuts.hFsrPhotonphi->Fill(phi);
//		setNoVertexCuts.hFsrPhotonpteta->Fill(eta, pt);

		if(!passVertex(vertices) /*&& !__isNtuple*/) continue;	// Veto disabled for ROUND0, re-enabled for ROUND1.

//		setNoMuonCuts.hFsrPhotonpt->Fill(pt);
//		setNoMuonCuts.hFsrPhotoneta->Fill(eta);
//		setNoMuonCuts.hFsrPhotonphi->Fill(phi);
//		setNoMuonCuts.hFsrPhotonpteta->Fill(eta, pt);

		electronveto = vetoElectrons(electrons);
		extramuonveto = vetoExtraMuons(muons, year);
		if(electronveto /*&& !__isNtuple*/) continue;			// Veto disabled for ROUND0, re-enabled for ROUND1.
		if(extramuonveto) continue;

//		prepare the pairs of muons
//

		bool dve_dlinnyx_spichki = false;	// Писатель: Что я сам выбрал? ОДНУ ДЛИННУЮ СРИЧКУ ИЗ ДВУХ ДЛИННЫХ!?
		for (analysis::core::Muons::const_iterator it=muons->begin(); it!=muons->end(); ++it){
			for (analysis::core::Muons::const_iterator jt=(it+1); jt!=muons->end(); ++jt)
			{
				if(!passMuons(*it, *jt, trigobjs, /*csets,*/ __isMC, event, luminosityBlock, year)) continue;
				dve_dlinnyx_spichki = true;
				if(it->_ptfsr >= jt->_ptfsr){
					muons1.push_back(*it); muons2.push_back(*jt);
				}
				else{
					muons1.push_back(*jt); muons2.push_back(*it);
				}
				break;
			}
			if(dve_dlinnyx_spichki) break;
		}
		if(!dve_dlinnyx_spichki) continue;	// Писатель: Да! Нет, это не клиника!

//		USE THIS FOR fsr photon identification
//		int idx = 0;
//		for(auto it = trigobjs->begin(); it != trigobjs->end(); ++it, ++idx){

		const Muon *triggerMuon = nullptr;
		match1 = passIsoMu24Leg(trigobjs, muons1.at(0), __isMC, event, luminosityBlock);
		match2 = passIsoMu24Leg(trigobjs, muons2.at(0), __isMC, event, luminosityBlock);
		if(match1 && match2){
			triggerMuon = (muons1.at(0)._ptfsr >= muons2.at(0)._ptfsr) ? &muons1.at(0) : &muons2.at(0);
		}
		else if(match1){
			triggerMuon = &muons1.at(0);
		}
		else if(match2){
			triggerMuon = &muons2.at(0);
		}
		if(!triggerMuon /*&& !__isNtuple*/) continue;	// Veto disabled for ROUND0, re-enabled for ROUND1.
		if(__isMC){
			try{
				const char* muid1_key = (muons1.at(0)._ptfsr<30) ? "NUM_TightID_DEN_TrackerMuons" : "NUM_MediumID_DEN_TrackerMuons";
				const char* muid2_key = (muons2.at(0)._ptfsr<30) ? "NUM_TightID_DEN_TrackerMuons" : "NUM_MediumID_DEN_TrackerMuons";
				const char* muiso1_key = (muons1.at(0)._ptfsr<30) ? "NUM_TightPFIso_DEN_TightID" : "NUM_LoosePFIso_DEN_MediumID";
				const char* muiso2_key = (muons2.at(0)._ptfsr<30) ? "NUM_TightPFIso_DEN_TightID" : "NUM_LoosePFIso_DEN_MediumID";
				const char* mutrig_key = (triggerMuon->_ptfsr<30) ? "NUM_IsoMu24_DEN_CutBasedIdTight_and_PFIsoTight" : "NUM_IsoMu24_DEN_CutBasedIdMedium_and_PFIsoMedium";
				const double muid1_eta = (muons1.at(0)._ptfsr<30) ? muons1.at(0)._eta : std::abs(muons1.at(0)._eta);	// NUM_MediumID_DEN_TrackerMuons -> Range: [0.0, 2.4)
				const double muid2_eta = (muons2.at(0)._ptfsr<30) ? muons2.at(0)._eta : std::abs(muons2.at(0)._eta);	// NUM_MediumID_DEN_TrackerMuons -> Range: [0.0, 2.4)
				sf_muid1 *= muon_ID_SF(muons1.at(0)._ptfsr, muid1_eta, year, "nominal", *cset_muonZ, muid1_key);
				sf_muid2 *= muon_ID_SF(muons2.at(0)._ptfsr, muid2_eta, year, "nominal", *cset_muonZ, muid2_key);
				sf_muiso1 *= muon_ISO_SF(muons1.at(0)._ptfsr, muons1.at(0)._eta, year, "nominal", *cset_muonZ, muiso1_key);
				sf_muiso2 *= muon_ISO_SF(muons2.at(0)._ptfsr, muons2.at(0)._eta, year, "nominal", *cset_muonZ, muiso2_key);
				sf_mutrig = (triggerMuon) ? muon_HLT_SF(triggerMuon->_ptfsr, triggerMuon->_eta, year, "nominal", *cset_muonZ, mutrig_key) : 1.;	// pt >= 26, -2.4 < eta < 2.4
				sf = sf_muid1*sf_muiso1*sf_muid2*sf_muiso2*sf_mutrig;
			}
			catch(...){
				cout<<"LAST VALUES:"<<endl;
				cout<<"Muon1 pt: "<<muons1.at(0)._pt<<", Muon1 eta: "<<muons1.at(0)._eta<<endl;
				cout<<"Muon2 pt: "<<muons2.at(0)._pt<<", Muon2 eta: "<<muons2.at(0)._eta<<endl;
				if(triggerMuon){
					cout<<"TMuon pt: "<<triggerMuon->_pt<<", TMuon eta: "<<triggerMuon->_eta<<endl;
				}
				else{
					cout<<"No matched trigger muon."<<endl;
				}
				throw std::runtime_error("Muon Z error.");
			}
		}
		// Jets
		std::vector<TLorentzVector> p4jets;
		std::vector<Jet> jets_selected;
		nJet_selected = 0;
		for(Jets::const_iterator it=jets->begin(); it!=jets->end(); ++it){
			double baseline_jetpt = (year==2024 && std::abs(it->_eta)>2.5 && std::abs(it->_eta)<3.0) ? 50. : _subleadJetPt;
			if(it->_ptcorr>baseline_jetpt && std::abs(it->_eta)<4.7 && (it->_jetId & 1<<1) != 0 && it->_passVetoMap){
//				if(__isNtuple){	// // COMMENTED OUT FOR ROUND0 SYNC, PUT BACK IN FOR ROUND1.
//					jets_selected.push_back(*it);
//					nJet_selected++;
//					continue;
//				}
				if(jetMuondR(it->_eta, it->_phi, muons1.at(0)._eta, muons1.at(0)._phi)>0.4 && jetMuondR(it->_eta, it->_phi, muons2.at(0)._eta, muons2.at(0)._phi)>0.4){
					jets_selected.push_back(*it);
					nJet_selected++;
					// Print out the jet's properties
					// cout<<"Jet passing selection: "<<endl<<"  pT:  "<<it->_pt<<" GeV"<<endl<<"  eta: "<<it->_eta<<endl<<"  eta: "<<it->_eta<<endl<<"  phi: "<<it->_phi<<endl<<"  mass: "<<it->_mass<<" GeV"<<endl;
				}
			}
		}

		// Sort jets by corrected pT (highest first)
		std::sort(
			jets_selected.begin(),
				  jets_selected.end(),
				  [](const Jet& a, const Jet& b) {
					  return a._ptcorr > b._ptcorr;
				  }
		);

		for (const auto& jet : jets_selected){
			TLorentzVector p4;
			p4.SetPtEtaPhiM(jet._ptcorr, jet._eta, jet._phi, jet._mass);
			p4jets.push_back(p4);
		}

		// Leading and subleading jets/muons
		mupt_lead = muons1.at(0)._ptfsr;
		mupt_sub = muons2.at(0)._ptfsr;
		mueta_lead = muons1.at(0)._etafsr;
		mueta_sub = muons2.at(0)._etafsr;
		muonidx_lead = muons1.at(0)._idx;
		muonidx_sub = muons2.at(0)._idx;
		if(jets_selected.size()>1){
			jetpt_lead = jets_selected[0]._ptcorr;
			jeteta_lead = jets_selected[0]._eta;
			jetidx0_lead = jets_selected[0]._idx;
			jetidtight_lead = ((jets_selected[0]._jetId & (1<<1)) != 0);
			jetidtightLV_lead = ((jets_selected[0]._jetId & (1<<2)) != 0);
			jetpt_sub = jets_selected[1]._ptcorr;
			jeteta_sub = jets_selected[1]._eta;
			jetidx0_sub = jets_selected[1]._idx;
			jetidtight_sub = ((jets_selected[1]._jetId & (1<<1)) != 0);
			jetidtightLV_sub = ((jets_selected[1]._jetId & (1<<2)) != 0);
		}
		else if(jets_selected.size()>0){
			jetpt_lead = jets_selected[0]._ptcorr;
			jeteta_lead = jets_selected[0]._eta;
			jetidx0_lead = jets_selected[0]._idx;
			jetidtight_lead = ((jets_selected[0]._jetId & (1<<1)) != 0);
			jetidtightLV_lead = ((jets_selected[0]._jetId & (1<<2)) != 0);
			jetpt_sub = -999.;
			jeteta_sub = -999.;
			jetidx0_sub = -1;
			jetidtight_sub = false;
			jetidtightLV_sub = false;
		}
		else{
			jetpt_lead = -999.;
			jeteta_lead = -999.;
			jetidx0_lead = -1;
			jetidtight_lead = false;
			jetidtightLV_lead = false;
			jetpt_sub = -999.;
			jeteta_sub = -999.;
			jetidx0_sub = -1;
			jetidtight_sub = false;
			jetidtightLV_sub = false;
		}

		categorize(trigobjs, jets_selected, p4jets, nJet_selected, dijet, muons1.at(0), muons2.at(0), dimuon, fsrphotons, vtx, *met, event_, effroot, isGenJet,
				*cset_btag, Y, sf_btag_l, sf_btag_m, cat_isGGH, cat_isVBF, mode0, mode1, jetidx1_lead, jetidx1_sub, bveto, passCategorize, __isMC, __isNtuple, pu*sf, 0, i, genWeight);

		Dimuon_mass = dimuon._mass;
		Dimuon_pt = dimuon._pt;
		Dimuon_massfsr = dimuon._massfsr;
		Dimuon_ptfsr = dimuon._ptfsr;

		signal = (event_._massRegion & 1<<0) != 0;			// Signal region
		HSideband = (event_._massRegion & 1<<1) != 0;		// Higgs sideband
		signalExt = (event_._massRegion & 1<<2) != 0;		// Signal extended
		ZSideband = (event_._massRegion & 1<<3) != 0;		// Z sideband
		ZSidebandRest = (event_._massRegion & 1<<4) != 0;	// Restricted Z sideband
		massInc = (event_._massRegion & 1<<5) != 0;			// Mass inclusive

		Dijet_pt = -999.;
		Dijet_eta = -999.;
		Dijet_deta = -999.;
		Dijet_mass = -999.;
		if(p4jets.size() >= 2){
			Dijet_pt = dijet._pt;
			Dijet_eta = dijet._eta;
			Dijet_deta = dijet._deta;
			Dijet_mass = dijet._mass;
		}

		if(__isNtuple && passCategorize) ntuple->Fill();
	} // Event loop ends here.

	if (__isNtuple){
		// Closing the Ntuple file
		fNtuple->cd();
		ntuple->Write();
		fNtuple->Close();
	}

	if(!__isNtuple){
		// MC Scaling
		for(auto set : {setNoCats, setnFsrZero, setnFsrNonzero, set01Jets, set2Jets, setAllJets}) set.scale(Norm);

		// Closing the output file
		outroot->Write();
		outroot->Close();
	}

	return;
}	// process() ends here.

void sigHandler(int sig)
{
	cout << "\n### Signal: " << sig << " caughter. Exiting...\n\n";
	__continueRunning = false;
}

void printCuts()
{
	std::cout << std::endl << "\033[4mCuts:				" << std::endl
		<< "_muonMatchedPt		= " << _muonMatchedPt << "	" << std::endl
		<< "_muonMatchedEta		= " << _muonMatchedEta << "	" << std::endl
		<< "_leadmuonPt		= " << _leadmuonPt << "	" << std::endl
		<< "_subleadmuonPt		= " << _subleadmuonPt << "	" << std::endl
		<< "_leadmuonEta		= " << _leadmuonEta << "	" << std::endl
		<< "_subleadmuonEta		= " << _subleadmuonEta << "	" << std::endl
		<< "_leadmuonIsoLoose	= " << _leadmuonIsoLoose << "	" << std::endl
		<< "_subleadmuonIsoLoose	= " << _subleadmuonIsoLoose << "	" << std::endl
		<< "_leadmuonIsoTight	= " << _leadmuonIsoTight << "	" << std::endl
		<< "_subleadmuonIsoTight	= " << _subleadmuonIsoTight << "	" << std::endl
		<< "_muondxy		= " << _muondxy << "	" << std::endl
		<< "_muondz			= " << _muondz << "	" << std::endl
		<< "_muon_dR		= " << _muon_dR << "	" << std::endl
		<< "_leadJetPt		= " << _leadJetPt << "	" << std::endl
		<< "_subleadJetPt		= " << _subleadJetPt << "	" << std::endl
		<< "_metPt			= " << _metPt << "	" << std::endl
		<< "_dijetdEta_VBFTight	= " << _dijetdEta_VBFTight << "	" << std::endl
		<< "_dijetMass_ggFTight	= " << _dijetMass_ggFTight << "	" << std::endl
		<< "_dimuonPt_ggFTight	= " << _dimuonPt_ggFTight << "	" << std::endl
		<< "_dimuonPt_01JetsTight	= " << _dimuonPt_01JetsTight << "	\033[0m" << std::endl << std::endl;
}

int main(int argc, char** argv)
{
	//gSystem->Load("libFWCoreFWLite");
	//FWLiteEnabler::enable();
	/*
	 *	Register signals
	 */
	signal(SIGABRT, &sigHandler);
	signal(SIGTERM, &sigHandler);
	signal(SIGINT, &sigHandler);

	std::string none;
	bool genPUMC = false;

	/*
	 *	Pare Options
	 */
	po::options_description desc("Allowed Program Options");
	desc.add_options()
		("help", "produce help messages")
		("input", po::value<std::string>(), "a file specifying all the ROOT files to process")
		("isMC", po::value<bool>(), "type of data: DATA vs MC")
		("isNtuple", po::value<bool>()->default_value(false), "Toggle the ntuple mode")
		("isCondor", po::value<bool>()->default_value(true), "Keeping this as true makes the progress bar update at every 12.5%, preventing condor log files from bloating")
		("ntest", po::value<Long64_t>()->default_value(std::numeric_limits<Long64_t>::max()), "The value of this flag sets a limit to the number of events for testing purposes.")
		("lumi", po::value<double>()->default_value(1.), "Luminosity value")
		("sigma_bkg", po::value<double>()->default_value(1.), "Cross section of the background process")
		("sumw", po::value<double>()->default_value(1.), "Sum of the weights")
		("output", po::value<std::string>(), "output file name")
		("effput", po::value<std::string>()->default_value(""), "b-tag efficiency input file name")
		("genPUMC", po::value<bool>(&genPUMC)->default_value(false), "true if should generate the MC PU file")
//		("puMC", po::value<std::string>(&none)->default_value("None"), "MC PU Reweight file")
//		("puDATA", po::value<std::string>(&none)->default_value("None"), "DATA PU Reweight file")
		("muonMatchedPt", po::value<double>(&_muonMatchedPt)->default_value(_muonMatchedPt), "Muon Matched Pt Cut")
		("muonMatchedEta", po::value<double>(&_muonMatchedEta)->default_value(_muonMatchedEta), "Muon Matched Eta Cut")
		("leadmuonPt", po::value<double>(&_leadmuonPt)->default_value(_leadmuonPt), "Muon Pt Cut")
		("subleadmuonPt", po::value<double>(&_subleadmuonPt)->default_value(_subleadmuonPt), "Muon Pt Cut")
		("leadmuonEta", po::value<double>(&_leadmuonEta)->default_value(_leadmuonEta), "Muon Eta Cut")
		("subleadmuonEta", po::value<double>(&_subleadmuonEta)->default_value(_subleadmuonEta), "Muon Eta Cut")
		("leadmuonIsoLoose", po::value<double>(&_leadmuonIsoLoose)->default_value(_leadmuonIsoLoose), "Muon Isolation Cut")
		("subleadmuonIsoLoose", po::value<double>(&_subleadmuonIsoLoose)->default_value(_subleadmuonIsoLoose), "Muon Isolation Cut")
		("leadJetPt", po::value<double>(&_leadJetPt)->default_value(_leadJetPt), "Lead Jet Pt Cut")
		("subleadJetPt", po::value<double>(&_subleadJetPt)->default_value(_subleadJetPt), "SubLeading Jet Pt Cut")
		("metPt", po::value<double>(&_metPt)->default_value(_metPt), "MET Pt Cut")
		("dijetdEta_VBFTight", po::value<double>(&_dijetdEta_VBFTight)->default_value(_dijetdEta_VBFTight), "DiJet deta VBFTight-Category Cut")
		("dijetMass_ggFTight", po::value<double>(&_dijetMass_ggFTight)->default_value(_dijetMass_ggFTight), "DiJet Mass ggFTight-Category Cut")
		("dimuonPt_ggFTight", po::value<double>(&_dimuonPt_ggFTight)->default_value(_dimuonPt_ggFTight), "DiMuon Pt ggFTight-Category Cut")
		("dimuonPt_01JetsTight", po::value<double>(&_dimuonPt_01JetsTight)->default_value(_dimuonPt_01JetsTight), "DiMuon Pt 01JetsTight-Category Cut")
	;

	po::variables_map vm;
	po::store(po::parse_command_line(argc, argv, desc), vm);
	po::notify(vm);

	if (vm.count("help") || argc<2)
	{
		std::cout << desc << std::endl;
		return 1;
	}

	//	Assign globals
	__inputfilename = vm["input"].as<std::string>();
	__isMC = vm["isMC"].as<bool>();
	__ntest = vm["ntest"].as<Long64_t>();
	__isNtuple = vm["isNtuple"].as<bool>();
	__isCondor = vm["isCondor"].as<bool>();
	__lumi = vm["lumi"].as<double>();
	__sigma_bkg = vm["sigma_bkg"].as<double>();
	__sumw = vm["sumw"].as<double>();
	__outputfilename = vm["output"].as<std::string>();
	__efffilename = vm["effput"].as<std::string>();
	__genPUMC = vm["genPUMC"].as<bool>();
//	__puMCfilename = vm["puMC"].as<std::string>();
//	__puDATAfilename = vm["puDATA"].as<std::string>();
	_muonMatchedPt = vm["muonMatchedPt"].as<double>();
	_muonMatchedEta = vm["muonMatchedEta"].as<double>();
	_leadmuonPt = vm["leadmuonPt"].as<double>();
	_subleadmuonPt = vm["subleadmuonPt"].as<double>();
	_leadmuonEta = vm["leadmuonEta"].as<double>();
	_subleadmuonEta = vm["subleadmuonEta"].as<double>();
	_leadmuonIsoLoose = vm["leadmuonIsoLoose"].as<double>();
	_subleadmuonIsoLoose = vm["subleadmuonIsoLoose"].as<double>();
	_leadJetPt = vm["leadJetPt"].as<double>();
	_subleadJetPt = vm["subleadJetPt"].as<double>();
	_metPt = vm["metPt"].as<double>();
	_dijetdEta_VBFTight = vm["dijetdEta_VBFTight"].as<double>();
	_dijetMass_ggFTight = vm["dijetMass_ggFTight"].as<double>();
	_dimuonPt_ggFTight = vm["dimuonPt_ggFTight"].as<double>();
	_dimuonPt_01JetsTight = vm["dimuonPt_01JetsTight"].as<double>();
	printCuts();

	//	start processing
	process();
	return 0;
}

// VIM DID NOT DELETE ANYTHING FROM THIS FILE SO FAR!!!!!!!
