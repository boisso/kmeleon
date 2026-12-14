/*
 *  Copyright (C) 2006 Dorian Boissonnade
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2, or (at your option)
 *  any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 *
 */

#pragma once

class nsIX509Cert;
#include "IBrowserFrameGlue.h"

#include "nsICommandManager.h"
#include "nsIClipboardCommands.h"
#include "nsPIDOMWindow.h"
#include "nsIDocShell.h"
#include "nsIDocument.h"
#include "nsISelection.h"
#include "nsIWebNavigation.h"
#include "nsIWebBrowser.h"
#include "nsIWebBrowserFocus.h"
#include "mozIDOMWindow.h"
#include "nsIWebBrowserPrint.h"
#include "nsIBaseWindow.h"
#include "nsIDOMNSEditableElement.h"
#include "nsIEditor.h"
#include "MozUtils.h"

class nsITypeAheadFind;
class nsIDOMKeyEvent;
class nsIPrintSettings;
class nsIWebBrowserFocus;

class CBrowserImpl;

class CBrowserWrapper
{
private:
	nsCOMPtr<nsIWebBrowser> mWebBrowser;
	nsCOMPtr<nsIBaseWindow> mBaseWindow;
	nsCOMPtr<nsIWebNavigation> mWebNav;
	nsCOMPtr<nsIWebBrowserFocus> mWebBrowserFocus;
	nsCOMPtr<nsITypeAheadFind> mTypeAhead;

	nsCOMPtr<nsIDOMEventTarget> mEventTarget;
	//nsCOMPtr<CDomEventListener> mDomEventListener;
	nsCOMPtr<nsIPrintSettings> mPrintSettings;
	nsCOMPtr<nsIDOMNode> mLastMouseActionNode;


	PRInt32 mChromeMask;
	PBROWSERFRAMEGLUE mpBrowserFrameGlue;
	PBROWSERGLUE mpBrowserGlue;

	BOOL mChromeContent;
	CWnd* mWndOwner;

	BOOL mIsDocumentLoading;
	BOOL mIsDOMLoaded;

public:
	CBrowserImpl* mpBrowserImpl;
	CBrowserWrapper(void);
	~CBrowserWrapper(void);

	BOOL CreateBrowser(CWnd* parent, uint32_t chromeFlags = 0);
	BOOL DestroyBrowser();
	CString GetTitle();
	CString GetURI(BOOL unescape = FALSE);
	BOOL LoadURL(LPCTSTR url, BOOL currentForRef = FALSE, BOOL allowFixup = FALSE);
	BOOL LoadURL(LPCTSTR url, LPCTSTR referrer, BOOL allowFixup = FALSE);

	CBrowserImpl *GetBrowserImpl() { return mpBrowserImpl; }
	void SetBrowserFrameGlue(PBROWSERFRAMEGLUE pBrowserFrameGlue);
	void SetBrowserGlue(PBROWSERGLUE pBrowserGlue);
	void SetChromeMask(INT mask) { mChromeMask = mask; }
	void SetPositionAndSize(int x, int y, int cx, int cy) { 
		if (mBaseWindow) mBaseWindow->SetPositionAndSize(0, 0, cx, cy, true);
	}
	void ShowScrollbars(BOOL visible);
	BOOL ScrollBy(int32_t dx, int32_t dy);

	void GoBack() { if (mWebNav) mWebNav->GoBack(); }
	void GoForward() { if (mWebNav) mWebNav->GoForward(); }
	void Stop() { if(mWebNav) mWebNav->Stop(nsIWebNavigation::STOP_ALL); }
	
	bool SetScrollPosition(POINT scroll)
	{
		nsCOMPtr<mozIDOMWindowProxy> dom;
		if (mWebBrowser) mWebBrowser->GetContentDOMWindow(getter_AddRefs(dom));
		if (!dom) return false;
		wchar_t script[64];
		_snwprintf(script, 64, L"window.scrollTo(%d,%d)", scroll.x, scroll.y);
		CString result;
		return ::InjectJS(dom, script, result);
	}

	POINT GetScrollPosition() 
	{
		POINT p = {0,0};
		nsCOMPtr<mozIDOMWindowProxy> dom;
		if (mWebBrowser) mWebBrowser->GetContentDOMWindow(getter_AddRefs(dom));
		if (dom) {
			CString r;
			if (::InjectJS(dom, L"window.scrollX+\",\"+window.scrollY", r)) {
				int32_t x = 0, y = 0;
				if (_stscanf_s(r, _T("%d,%d"), &x, &y) == 2) {
					p.x = x;
					p.y = y;
				}
			}
		}
		return p;
	}

	BOOL AllowJS(bool allow) 
	{
		nsCOMPtr<nsIDocShell> ds = GetDocShell();
		return NS_SUCCEEDED(ds->SetAllowJavascript(allow));
	}

	BOOL IsJSAllowed()
	{
		nsCOMPtr<nsIDocShell> ds = GetDocShell();
		bool res = false;
		ds->GetAllowJavascript(&res);
		return res;
	}

	BOOL GetEditor2(nsCOMPtr<nsPIDOMWindowOuter> piWin, nsCOMPtr<nsIEditor>& editor)
	{
		if (!piWin) return FALSE;
		nsIDocShell* docShell = piWin->GetDocShell();
		if (!docShell) return FALSE;

		docShell->GetEditor(getter_AddRefs(editor));
		NS_ENSURE_TRUE(editor, FALSE);
		return TRUE;
	}

	BOOL GetEditor1(nsCOMPtr<nsIEditor>& editor)
	{
		nsresult rv;

		NS_ENSURE_TRUE(mWebBrowserFocus, FALSE);

		nsCOMPtr<nsIDOMElement> elem;
		rv = mWebBrowserFocus->GetFocusedElement(getter_AddRefs(elem));
		NS_ENSURE_TRUE(elem, FALSE);

		nsCOMPtr<nsIDOMNSEditableElement> ee(do_QueryInterface(elem));
		NS_ENSURE_TRUE(ee, FALSE);

		rv = ee->GetEditor(getter_AddRefs(editor));
		NS_ENSURE_TRUE(editor, FALSE);

		return TRUE;
	}

	BOOL CanCopy2()
	{
		// Modern equivalent: the docShell's clipboard commands know whether the
		// current selection (editable or not) can be copied.
		bool ret = false;
		nsCOMPtr<nsIClipboardCommands> clipCmds = do_GetInterface(mWebBrowser);
		if (clipCmds) clipCmds->CanCopySelection(&ret);
		return ret;
	}

	BOOL Reload(bool force)
	{
		PRUint32 loadFlags = nsIWebNavigation::LOAD_FLAGS_NONE;
		if (force) loadFlags = nsIWebNavigation::LOAD_FLAGS_BYPASS_CACHE | 
			nsIWebNavigation::LOAD_FLAGS_BYPASS_PROXY;
		nsresult rv = mWebNav->Reload(loadFlags); 
		return NS_SUCCEEDED(rv);
	}

	BOOL CanGoBack()
	{
		bool ret = false;
		if (mWebNav) mWebNav->GetCanGoBack(&ret);
		return ret;
	}

	BOOL CanGoForward()
	{
		bool ret = false;
		if (mWebNav) mWebNav->GetCanGoForward(&ret);
		return ret;
	}

	BOOL CanCut()
	{
		bool ret = false;
		nsCOMPtr<nsIClipboardCommands> clipCmds = do_GetInterface(mWebBrowser);
		if (clipCmds) clipCmds->CanCutSelection(&ret);
		return ret;
	}

	BOOL CanCopy()
	{
		bool ret = false;
		nsCOMPtr<nsIClipboardCommands> clipCmds = do_GetInterface(mWebBrowser);
		if (clipCmds) clipCmds->CanCopySelection(&ret);
		return ret;
	}

	BOOL CanPaste()
	{
		bool ret = false;
		nsCOMPtr<nsIClipboardCommands> clipCmds = do_GetInterface(mWebBrowser);
		if (clipCmds) clipCmds->CanPaste(&ret);
		return ret;
	}

	BOOL CanCopyImage()
	{
		bool ret = false;
		nsCOMPtr<nsIClipboardCommands> clipCmds = do_GetInterface(mWebBrowser);
		if (clipCmds) clipCmds->CanCopyImageContents(&ret);
		return ret;
	}

	void Cut()
	{
		nsCOMPtr<nsIClipboardCommands> clipCmds = do_GetInterface(mWebBrowser);
		if (clipCmds) clipCmds->CutSelection();
	}

	void Copy()
	{
		nsCOMPtr<nsIClipboardCommands> clipCmds = do_GetInterface(mWebBrowser);
		if (clipCmds) clipCmds->CopySelection();
	}

	void Paste()
	{
		nsCOMPtr<nsIClipboardCommands> clipCmds = do_GetInterface(mWebBrowser);
		if (clipCmds) clipCmds->Paste();
	}

	void CopyImage()
	{
		nsCOMPtr<nsIClipboardCommands> clipCmds = do_GetInterface(mWebBrowser);
		if (clipCmds) clipCmds->CopyImageContents();
	}

	void SelectAll()
	{
		nsCOMPtr<nsIClipboardCommands> clipCmds = do_GetInterface(mWebBrowser);
		if (clipCmds) clipCmds->SelectAll();
	}

	void SelectNone()
	{
		nsCOMPtr<nsIClipboardCommands> clipCmds = do_GetInterface(mWebBrowser);
		if (clipCmds) clipCmds->SelectNone();
	}

	void DoCommand(const char* cmd)
	{
		nsCOMPtr<nsICommandManager> commandMgr(do_GetInterface(mWebBrowser));
		if (commandMgr) commandMgr->DoCommand(cmd, nullptr, nullptr);
	}

	BOOL CanDoCommand(const char* cmd)
	{
		bool ret = false;
		nsCOMPtr<nsICommandManager> commandMgr(do_GetInterface(mWebBrowser));
		if (commandMgr)commandMgr->IsCommandEnabled(cmd, nullptr, &ret);
		return ret;
	}

	void Undo()
	{
		DoCommand("cmd_undo");
	}

	BOOL CanUndo()
	{
		return CanDoCommand("cmd_undo");
	}

	void Delete()
	{
		DoCommand("cmd_delete");
	}

	BOOL CanDelete()
	{
		return CanDoCommand("cmd_delete");
	}

	void Redo()
	{
		DoCommand("cmd_redo");
	}

	BOOL CanRedo()
	{
		return CanDoCommand("cmd_redo");
	}

	void GetCurrentURI(nsIURI** aURI)
	{
		nsCOMPtr<nsIURI> uri;
		mWebNav->GetCurrentURI(getter_AddRefs(uri));
		NS_IF_ADDREF(*aURI = uri);
	}

	void GetReferringURI(nsIURI** aURI)
	{
		nsCOMPtr<nsIURI> uri;
		mWebNav->GetReferringURI(getter_AddRefs(uri));
		NS_IF_ADDREF(*aURI = uri);
	}

	BOOL IsBusy()
	{
		nsCOMPtr<nsIDocShell> docShell(do_GetInterface(mWebBrowser));
		NS_ENSURE_TRUE(docShell, FALSE);

		PRUint32 flags;
		docShell->GetBusyFlags(&flags);
		return flags != nsIDocShell::BUSY_FLAGS_NONE;
	}	

	void FocusFirstElement() 
	{
		NS_ENSURE_TRUE(mWebBrowserFocus, );
		mWebBrowserFocus->Activate();
		mWebBrowserFocus->SetFocusAtFirstElement();
	}

	void FocusLastElement() 
	{
		NS_ENSURE_TRUE(mWebBrowserFocus, );
		mWebBrowserFocus->Activate();
		mWebBrowserFocus->SetFocusAtLastElement();
	}

	already_AddRefed<nsIWebBrowser> GetWebBrowser() const
	{
		//nsIWebBrowser* browser;
		//NS_IF_ADDREF(browser = mWebBrowser);
		nsCOMPtr<nsIWebBrowser> browser = mWebBrowser;
		return browser.forget();
	}

	already_AddRefed<mozIDOMWindowProxy> GetContentWindow() const
	{
		nsCOMPtr<mozIDOMWindowProxy> dom;
		if (mWebBrowser) mWebBrowser->GetContentDOMWindow(getter_AddRefs(dom));
		return dom.forget();
	}

	NS_IMETHODIMP GetWebBrowser(nsIWebBrowser **aWebBrowser) const
	{
		*aWebBrowser = mWebBrowser;
		NS_IF_ADDREF(*aWebBrowser);
		return NS_OK;
	}

	void SetVisible(BOOL aVisible);
	void SetActive(BOOL aActive);
	int GetSecurityState();

	BOOL GetCharset(char* aCharset);
	BOOL ForceCharset(const char *aCharSet);
	CString GetLang();

	BOOL Print();
	BOOL PrintPreview();
	BOOL InitPrintSettings();
	void PrintSetup();

	BOOL IsPrintPreview() {
		nsCOMPtr<nsIWebBrowserPrint> print(do_GetInterface(mWebBrowser));
		NS_ENSURE_TRUE(print, FALSE);

		bool isPreview = false;
		nsresult rv = print->GetDoingPrintPreview(&isPreview);
		return isPreview;
	}

	already_AddRefed<nsIContentViewer> GetContentViewer();
	BOOL SetFullZoom(float textzoom);
	float GetFullZoom();
	BOOL ChangeFullZoom(int change);

	BOOL SetTextSize(float textzoom);
	float GetTextSize();
	BOOL ChangeTextSize(int change);	
	BOOL GetSHistory(nsISHistory **aSHistory);
	BOOL CloneSHistory(CBrowserWrapper* newWebBrowser);
	BOOL GotoHistoryIndex(UINT index);
	BOOL GetSHistoryState(int& index, int& count);
	BOOL GetSHistoryInfoAt(PRInt32 index, CString& title, CString& url);

	BOOL GetSelectionInsideForm(nsIDOMElement *element, nsString &aSelText);
	BOOL GetSelection(CString&);
	BOOL GetUSelection(nsString&);
	BOOL InjectCSS(const wchar_t* userStyleSheet);
	BOOL InjectJS(const wchar_t* userJS, CString& result, bool bTopWindow = true);
	BOOL GetSecurityInfo(CString &sign);
	BOOL ShowCertificate();
	BOOL ViewContentContainsFrames();
	BOOL Highlight(const PRUnichar* backcolor, const PRUnichar* word, BOOL matchCase);
	BOOL InputHasFocus(bool typeahead = true);
	BOOL IsClickable(nsIDOMElement* element);
	BOOL IsInputOrObject(nsIDOMElement* element);
	CString GetFrameURL(nsIDOMNode* aNode = NULL);
	CString GetDocURL(nsIDOMNode* aNode = NULL);

	already_AddRefed<nsISupports> GetPageDescriptor(BOOL focus = FALSE);
	BOOL CanSave();
	BOOL SaveURL(LPCTSTR url, LPCTSTR filename = NULL);
	BOOL SaveDocument(BOOL frame, LPCTSTR filename = NULL);
	BOOL Find(const wchar_t* searchString, 
		   BOOL matchCase,
		   BOOL wrapAround,
		   BOOL backwards,
		   BOOL ahead);
	bool TypeAheadFind(nsIDOMKeyEvent* keyEvent);
	void EndTypeAheadFind();
	nsString mSearchString;
	BOOL GetCertificate(nsIX509Cert** certificate);
	nsIDocShell* GetDocShell();
/*	void SetMatchCase(BOOL);
	void SetWrapAround(BOOL);
	wchar_t* GetSearchString();
#ifdef FINDBAR_USE_TYPEAHEAD
//	BOOL Find(const wchar_t* searchString);
#else
//	BOOL Find(const wchar_t* searchString, BOOL ahead);
#endif
	//BOOL FindNext(BOOL backward);*/

private:
	BOOL AddListeners(void);
	void RemoveListeners(void);
	BOOL _GetSelection(mozIDOMWindowProxy* dom, nsAString& aSelText);
	BOOL _InjectCSS(mozIDOMWindowProxy* dom, const wchar_t* userStyleSheet);
	BOOL _Highlight(mozIDOMWindowProxy* dom, const PRUnichar* backcolor, const PRUnichar* word, BOOL matchCase);
	BOOL _Save(nsIURI* aURI, nsIDOMDocument* aDocument, LPCTSTR filename, nsIURI* aReferrer, nsISupports* aDescriptor);	
	bool CheckNode(nsIDOMElement* elem);
	

#ifndef FINDBAR_USE_TYPEAHEAD
	void CollapseSelToStartInFrame(mozIDOMWindowProxy* dom);
#endif
};
