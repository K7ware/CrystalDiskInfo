#pragma once

#include <atlfile.h>
#include <share.h>

//------------------------------------------------
// SMART history (local text mode, CR/LF)
//------------------------------------------------

inline BOOL AppendTextFx(LPCTSTR path, LPCTSTR text)
{
	FILE* fp = _tfsopen(path, _T("at"), _SH_DENYRW);
	if (!fp) { return FALSE; }
	BOOL result = _fputts(text, fp) >= 0;
	return fclose(fp) == 0 && result;
}

class CTextFileFx
{
public:
	CTextFileFx() = default;
	CTextFileFx(const CTextFileFx&) = delete;
	CTextFileFx& operator=(const CTextFileFx&) = delete;
	~CTextFileFx() { Close(); }
	BOOL Open(LPCTSTR path)
	{
		Close();
		m_File = _tfsopen(path, _T("rt"), _SH_DENYRW);
		return m_File != NULL;
	}
	void Close()
	{
		if (m_File) { fclose(m_File); m_File = NULL; }
	}
	void SeekToBegin() { rewind(m_File); }
	BOOL ReadString(CString& line)
	{
		line.Empty();
		int c;
		while ((c = _fgettc(m_File)) != _TEOF)
		{
			if (c == '\n') { return TRUE; }
			if (c != 0) { line += (TCHAR)c; }
		}
		return !line.IsEmpty();
	}
private:
	FILE* m_File = NULL;
};

//------------------------------------------------
// Open / Save As
//------------------------------------------------

inline BOOL FileDialogFx(HWND hWnd, BOOL open, CString& path, CString filter, LPCTSTR ext = _T(""))
{
	TCHAR fileName[MAX_PATH] = {};
	if (!open) { _tcscpy_s(fileName, path); }
	filter.Replace(_T('|'), _T('\0'));

	OPENFILENAME ofn = { sizeof(ofn) };
	ofn.hwndOwner = hWnd;
	ofn.lpstrFilter = filter;
	ofn.nFilterIndex = 1;
	ofn.lpstrFile = fileName;
	ofn.nMaxFile = _countof(fileName);
	ofn.lpstrDefExt = ext;
	ofn.Flags = OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT | OFN_EXPLORER | OFN_NOCHANGEDIR;
	if (open ? !GetOpenFileName(&ofn) : !GetSaveFileName(&ofn)) { return FALSE; }
	path = fileName;
	return TRUE;
}
